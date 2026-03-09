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
  macos_version = "sequoia"
  macports_gcc_version = "14"
  macports_fyaml_version = "0.8"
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

  # Install MacPorts:
  provisioner "shell" {
    inline = [<<-EOF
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
	echo 'export PATH="/opt/local/bin:/opt/local/sbin:$${PATH}"' > "$${HOME}/.macports_zprofile"
	echo '. "$${HOME}/.macports_zprofile"' >> "$${HOME}/.zprofile"
    EOF
    ]
  }

  # Install packages required for CI integration:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	. "$${HOME}/.macports_zprofile"
	sudo port -N install \
	  gitlab-runner
    EOF
    ]
  }

  # Install building tools and YAC dependencies:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	. "$${HOME}/.macports_zprofile"
	sudo port -N install \
	  autoconf \
	  automake \
	  cmake \
	  gcc${local.macports_gcc_version} \
	  ${local.macports_mpi_name}-gcc${local.macports_gcc_version} \
	  netcdf
	sudo port uninstall -N leaves
    EOF
    ]
  }

  # Install libfyaml, which is currently not available via MacPorts:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	mkdir -p libfyaml
	(
	  cd libfyaml
	  curl -fsSL \
	    https://github.com/pantoniou/libfyaml/releases/download/v${local.macports_fyaml_version}/libfyaml-${local.macports_fyaml_version}.tar.gz | \
	    tar xz --strip-components=1
	  ./configure --prefix=/opt/ci/macports/fyaml
	  make -j ${var.cpu_count}
	  sudo make install
	)
	rm -rf libfyaml
    EOF
    ]
  }

  # Select the compiler and MPI compiler wrappers:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	. "$${HOME}/.macports_zprofile"
	sudo port select --set gcc mp-gcc${local.macports_gcc_version}
	sudo port select --set mpi ${local.macports_mpi_name}-gcc${local.macports_gcc_version}-fortran
	test '${local.macports_mpi_name}' != 'openmpi' || {
	  echo 'export PRTE_MCA_rmaps_default_mapping_policy=:oversubscribe' >> "$${HOME}/.macports_zprofile"
        }
    EOF
    ]
  }

  # Install YAXT:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	. "$${HOME}/.macports_zprofile"
	mkdir -p yaxt
	(
	  cd yaxt
	  curl -fsSL \
	    https://gitlab.dkrz.de/dkrz-sw/yaxt/-/archive/${var.yaxt_tag}/yaxt-${var.yaxt_tag}.tar.gz | \
	    tar xz --strip-components=1
	  ./configure \
	    --disable-maintainer-mode \
	    --disable-static \
	    --prefix=/opt/ci/macports/yaxt \
	    --with-on-demand-check-programs \
	    --without-example-programs \
	    --without-perf-programs
	  make -j ${var.cpu_count}
	  sudo make install
	)
	rm -rf yaxt
    EOF
    ]
  }

  # Copy the requirements:
  provisioner "file" {
    source      = var.pip_requirements
    destination = "requirements.txt"
  }

  # Install Python environment:
  provisioner "shell" {
    inline = [<<-EOF
	set -uxo pipefail
	. "$${HOME}/.macports_zprofile"
	sudo python3 -mvenv /opt/ci/macports/python
	export PIP_NO_CACHE_DIR=true
	sudo -E /opt/ci/macports/python/bin/python3 \
	  -mpip --verbose install --upgrade pip
	# The wheel version of mpi4py does not contain an LC_RPATH entry pointing to
	# the custom installation prefix of the MPI library:
	#   1. The default CFLAGS are meant for clang, but we build with gcc,
	#      therefore, we drop all clang flags that are not supported by gcc:
	export CFLAGS='-Wno-unused-result -Wsign-compare -Wunreachable-code -fno-common -dynamic -DNDEBUG -g -fwrapv -O3 -Wall -Werror=implicit-function-declaration -Wno-error=unreachable-code -Wno-error=unused-but-set-variable -Wno-unknown-warning-option'
	#   2. The default ARCHFLAGS contain '-arch x86_64', which is not supported by
	#      the gcc in use:
	export ARCHFLAGS='-arch arm64'
	#   3. Avoid linker warnings:
	export MACOSX_DEPLOYMENT_TARGET=$(sw_vers -productVersion)
	sudo -E /opt/ci/macports/python/bin/python3 \
	  -mpip --verbose install --no-binary=mpi4py \
	  --requirement=requirements.txt
	rm requirements.txt
	echo 'export PATH="/opt/ci/macports/python/bin:$${PATH}"' >> "$${HOME}/.macports_zprofile"
    EOF
    ]
  }
}
