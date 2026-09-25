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

source "tart-cli" "tart" {
  vm_base_name = "registry.gitlab.dkrz.de/mpim-services/ci-runners/macos-homebrew:tahoe"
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
	sw_vers
	echo "CPU cores:\t\t$(sysctl -n hw.ncpu)"
	echo "Memory GB:\t\t$(( $(sysctl -n hw.memsize)/1000/1000/1000 ))"
    EOF
    ]
  }

  # Install building tools and YAC dependencies with Homebrew:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.zprofile"
	set -uxo pipefail
	brew update
	brew install \
	  autoconf \
	  automake \
	  cmake \
	  libfyaml \
	  netcdf \
	  open-mpi \
	  python
	brew autoremove
	echo 'export PRTE_MCA_rmaps_default_mapping_policy=:oversubscribe' >> "$${HOME}/.zprofile"
    EOF
    ]
  }

  # Install YAXT:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.zprofile"
	set -uxo pipefail
	mkdir yaxt
	(
	  cd yaxt
	  curl -fsSL --retry 5 --retry-delay 10 --retry-connrefused \
	    https://gitlab.dkrz.de/dkrz-sw/yaxt/-/archive/${var.yaxt_tag}/yaxt-${var.yaxt_tag}.tar.gz | \
	    tar xz --strip-components=1
	  ./configure \
	    --disable-dependency-tracking \
	    --disable-maintainer-mode \
	    --disable-silent-rules \
	    --disable-static \
	    --enable-option-checking=fatal \
	    --enable-shared \
	    --prefix=/opt/ci/yaxt \
	    --with-on-demand-check-programs \
	    --without-example-programs \
	    --without-perf-programs
	  make "-j$(sysctl -n hw.ncpu)"
	  sudo make install
	)
	rm -rf yaxt
    EOF
    ]
  }

  # Create Python virtual environment:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.zprofile"
	set -uxo pipefail
	sudo python3 -mvenv /opt/ci/python
	sudo -H /opt/ci/python/bin/python -mpip --no-cache-dir install --upgrade pip
    EOF
    ]
  }

  # Copy PIP requirements:
  provisioner "file" {
    source      = var.pip_requirements
    destination = "requirements.txt"
  }

  # Install the required Python packages:
  provisioner "shell" {
    inline = [<<-EOF
	source "$${HOME}/.zprofile"
	set -uxo pipefail
	sudo -H /opt/ci/python/bin/python -mpip --no-cache-dir install \
	  --requirement=requirements.txt
	rm requirements.txt
    EOF
    ]
  }
}
