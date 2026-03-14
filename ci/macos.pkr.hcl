# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: CC0-1.0

packer {
  required_plugins {
    tart = {
      version = ">= 1.12.0"
      source = "github.com/cirruslabs/tart"
    }
  }
}

variable "vm_name" {
  type = string
}

variable "cpu_count" {
  type = number
  default = 4
}

variable "memory_gb" {
  type = number
  default = 8
}

variable "yaxt_tag" {
  type = string
}

variable "pip_requirements" {
  type = string
}

locals {
  macos_version = "tahoe"
  homebrew_mpi_name = "open-mpi"  # mpich or open-mpi
  macports_gcc_version = "15"
  macports_fyaml_version = "0.9.5"
  macports_mpi_name = "mpich"  # mpich or openmpi
}

source "tart-cli" "tart" {
  vm_base_name = "ghcr.io/cirruslabs/macos-${local.macos_version}-vanilla:latest"
  vm_name = var.vm_name
  cpu_count = var.cpu_count
  memory_gb = var.memory_gb
  ssh_username = "admin"
  ssh_password = "admin"
}

build {
  sources = ["source.tart-cli.tart"]

  # Print VM system information to the log:
  provisioner "shell" {
    inline = [<<-EOF
	cat > "$${HOME}/.init" <<\_EOF
	sw_vers
	echo "CPU cores:\t\t$(sysctl -n hw.ncpu)"
	echo "Memory GB:\t\t$(( $(sysctl -n hw.memsize)/1024/1024/1024 ))"
	_EOF
	source "$${HOME}/.init"
    EOF
    ]
  }

  # Install Comman Line Tools:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	touch /tmp/.com.apple.dt.CommandLineTools.installondemand.in-progress
	softwareupdate --list | \
	  sed -n 's|.*Label: \(Command Line Tools .*\)|\1|p' | \
	  xargs -I '{}' softwareupdate --install '{}'
	rm /tmp/.com.apple.dt.CommandLineTools.installondemand.in-progress
    EOF
    ]
  }

  # Create the environment initialization scripts:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	{
	  echo "export PATH='$${PATH}'"
	  echo 'export MAKEFLAGS="--jobs=$(sysctl -n hw.ncpu)"'
	} >> "$${HOME}/.init"
	cp "$${HOME}/.init" "$${HOME}/.homebrew"
	mv "$${HOME}/.init" "$${HOME}/.macports"
    EOF
    ]
  }

  # Install Homebrew:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.homebrew"
	set -uxo pipefail
	/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
	{
	  echo 'eval "$(/opt/homebrew/bin/brew shellenv)"'
	  echo 'export HOMEBREW_NO_AUTO_UPDATE=1'
	  echo 'export HOMEBREW_NO_INSTALL_CLEANUP=1'
	} >> "$${HOME}/.homebrew"
    EOF
    ]
  }

  # Install and configure packages required for CI integration:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.homebrew"
	set -uxo pipefail
	brew install gitlab-runner
	# Make gitlab-runner available to the executor immediately after login:
	echo 'export PATH="/opt/homebrew/bin:$${PATH}"' >> "$${HOME}/.zprofile"
	# Prevent git from accessing the keychain:
	git config --global --replace-all credential.helper ''
    EOF
    ]
  }

  # Install MacPorts:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.macports"
	set -uxo pipefail
	# Get the URL for the latest MacPorts release for the current version of
	# macOS (there should be an easier way to get it, but we could not find it):
	macos_major_version=$(sw_vers -productVersion | cut -d. -f1)
	macports_url=$(
	  curl -fsSL https://www.macports.org/install.php | \
	    grep -o "http.*/MacPorts-.*-$${macos_major_version}-[A-Z][a-z]\+\.pkg" | \
	    head -1
	)
	curl -fsSL "$${macports_url}" -o macports.pkg
	sudo installer -pkg macports.pkg -target /
	rm macports.pkg
	echo 'export PATH="/opt/local/bin:/opt/local/sbin:$${PATH}"' >> "$${HOME}/.macports"
    EOF
    ]
  }

  # Install building tools and YAC dependencies with Homebrew:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.homebrew"
	set -uxo pipefail
	brew install \
	  ${local.homebrew_mpi_name} \
	  autoconf \
	  automake \
	  cmake \
	  libfyaml \
	  netcdf
	brew autoremove
	{
	  echo "export FYAML_ROOT='/opt/homebrew'"
	  echo "export NETCDF_ROOT='/opt/homebrew'"
	} >> "$${HOME}/.homebrew"
    EOF
    ]
  }

  # Install building tools and YAC dependencies with MacPorts:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.macports"
	set -uxo pipefail
	sudo port -N install \
	  ${local.macports_mpi_name}-gcc${local.macports_gcc_version} \
	  autoconf \
	  automake \
	  cmake \
	  gcc${local.macports_gcc_version} \
	  netcdf
	sudo port uninstall -N leaves
	echo "export NETCDF_ROOT='/opt/local'" >> "$${HOME}/.macports"
    EOF
    ]
  }

  # Install libfyaml, which is not available via MacPorts:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.macports"
	set -uxo pipefail
	mkdir libfyaml
	(
	  cd libfyaml
	  curl -fsSL \
	    https://github.com/pantoniou/libfyaml/releases/download/v${local.macports_fyaml_version}/libfyaml-${local.macports_fyaml_version}.tar.gz | \
	    tar xz --strip-components=1
	  ./configure \
	    --disable-dependency-tracking \
	    --disable-shave \
	    --disable-silent-rules \
	    --disable-static \
	    --enable-option-checking=fatal \
	    --enable-shared \
	    --prefix=/opt/ci/macports/fyaml
	  make
	  sudo make install
	)
	rm -rf libfyaml
	echo "export FYAML_ROOT='/opt/ci/macports/fyaml'" >> "$${HOME}/.macports"
    EOF
    ]
  }

  # Select the MacPorts-prvided compiler and MPI compiler wrappers:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.macports"
	set -uxo pipefail
	sudo port select --set gcc mp-gcc${local.macports_gcc_version}
	sudo port select --set mpi ${local.macports_mpi_name}-gcc${local.macports_gcc_version}-fortran
    EOF
    ]
  }

  # Export MPI-specific environment variables:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	test '${local.homebrew_mpi_name}' != 'open-mpi' || {
	  echo 'export PRTE_MCA_rmaps_default_mapping_policy=:oversubscribe' >> "$${HOME}/.homebrew"
        }
	test '${local.macports_mpi_name}' != 'openmpi' || {
	  echo 'export PRTE_MCA_rmaps_default_mapping_policy=:oversubscribe' >> "$${HOME}/.macports"
        }
    EOF
    ]
  }

  # Install YAXT:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	mkdir yaxt
	(
	  cd yaxt
	  curl -fsSL \
	    https://gitlab.dkrz.de/dkrz-sw/yaxt/-/archive/${var.yaxt_tag}/yaxt-${var.yaxt_tag}.tar.gz | \
	    tar xz --strip-components=1
	  for provider in homebrew macports; do
	    mkdir "$${provider}"
	    (
	      cd "$${provider}"
	      { set +x; source "$${HOME}/.$${provider}"; set -x; } 2>/dev/null
	      ../configure \
	        --disable-dependency-tracking \
	        --disable-maintainer-mode \
	        --disable-silent-rules \
	        --disable-static \
	        --enable-option-checking=fatal \
	        --enable-shared \
	        --prefix="/opt/ci/$${provider}/yaxt" \
	        --with-on-demand-check-programs \
	        --without-example-programs \
	        --without-perf-programs
	      make
	      sudo make install
	      echo "export YAXT_ROOT='/opt/ci/$${provider}/yaxt'" >> "$${HOME}/.$${provider}"
	    )
	  done
	)
	rm -rf yaxt
    EOF
    ]
  }

  # Create Python virtual environments:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	for provider in homebrew macports; do
	  sudo python3 -mvenv "/opt/ci/$${provider}/python"
	  PYTHON="/opt/ci/$${provider}/python/bin/python"
	  sudo -H "$${PYTHON}" -mpip --no-cache-dir install --upgrade pip
	  {
	    echo "export PYTHON='$${PYTHON}'"
	    # Avoid linker warnings when building Python extensions:
	    echo "export MACOSX_DEPLOYMENT_TARGET='$(sw_vers -productVersion)'"
	    echo "export ARCHFLAGS='-arch arm64'"
	  } >> "$${HOME}/.$${provider}"
	done
    EOF
    ]
  }

  # Copy the requirements:
  provisioner "file" {
    source      = var.pip_requirements
    destination = "requirements.txt"
  }

  # Install the requirements to work with Homebrew-provided software:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.homebrew"
	set -uxo pipefail
	sudo -H "$${PYTHON}" -mpip --no-cache-dir install \
	  --requirement=requirements.txt
    EOF
    ]
  }

  # Install the requirements to work with MacPorts-provided software:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.macports"
	set -uxo pipefail
	# The wheel version of mpi4py does not contain an LC_RPATH entry pointing to
	# the installation prefix of the MacPorts-provided MPI library. Therefore, we
	# build the module from the source files. However, the default CFLAGS are meant
	# for clang. To build with gcc, we have to drop all unsupported flags:
	export CFLAGS='-Wno-unused-result -Wsign-compare -Wunreachable-code -fno-common -dynamic -DNDEBUG -g -fwrapv -O3 -Wall -Werror=implicit-function-declaration -Wno-error=unreachable-code -Wno-error=unused-but-set-variable -Wno-unknown-warning-option'
	sudo -HE "$${PYTHON}" -mpip --verbose --no-cache-dir install \
	  --no-binary=mpi4py --requirement=requirements.txt
    EOF
    ]
  }

  # Clean up and show the environment initialization scripts:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	rm requirements.txt
	cat "$${HOME}/.homebrew" >&2
	cat "$${HOME}/.macports" >&2
    EOF
    ]
  }
}
