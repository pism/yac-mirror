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

variable "macos_version" {
  type = string
}

variable "gcc_version" {
  type = string
}

variable "fyaml_version" {
  type = string
}

variable "yaxt_tag" {
  type = string
}

source "tart-cli" "tart" {
  vm_base_name = "ghcr.io/cirruslabs/macos-${var.macos_version}-vanilla:latest"
  vm_name = var.vm_name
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
	  gcc${var.gcc_version} \
	  mpich-gcc${var.gcc_version} \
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
	    https://github.com/pantoniou/libfyaml/releases/download/v${var.fyaml_version}/libfyaml-${var.fyaml_version}.tar.gz | \
	    tar xz --strip-components=1
	  ./configure --prefix=/opt/ci/macports/fyaml
	  make -j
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
	sudo port select --set gcc mp-gcc${var.gcc_version}
	sudo port select --set mpi mpich-gcc${var.gcc_version}-fortran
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
	  make -j
	  sudo make install
	)
	rm -rf yaxt
    EOF
    ]
  }
}
