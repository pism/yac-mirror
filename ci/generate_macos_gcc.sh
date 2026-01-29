#!/bin/sh

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: CC0-1.0

vm_base_image='macos-sequoia-vanilla:latest'
vm_dest_name='registry.gitlab.dkrz.de/yac/yac-dev/macos-gcc:1'

set -eu

# Fail early if tart is not available:
tart --version

vm_local_name="${vm_base_image}-yac-ci"

# Set up a clean-up:
cleanup() {
  test -z "${askpass-}" || rm -f "${askpass}"
  test -z "${sshconfig-}" || rm -f "${sshconfig}"
  test -z "${vm_pid-}" || kill "${vm_pid}"
  tart delete "${vm_local_name}"
}
trap cleanup EXIT

# Fetch and clone the base image:
tart pull "ghcr.io/cirruslabs/${vm_base_image}"
tart clone "ghcr.io/cirruslabs/${vm_base_image}" "${vm_local_name}"

# Run the virtual machine in the background:
tart run --no-graphics "${vm_local_name}" &
vm_pid=$!

# Wait for the virtual machine to boot:
echo 'Waiting for the virtual machine to boot...'
for attempt in $(seq 10); do
  sleep 3
  vm_ip=$(tart ip "${vm_local_name}") || continue
  break
done
test -n "${vm_local_name}" && {
  echo 'The virtual machine is ready!'
} || {
  echo 'Failed to connect to the virtual machine'
  exit 1
}

# Create a shell script to pass the password to ssh:
askpass=$(mktemp)
cat >"${askpass}" <<\_EOF
#!/bin/sh
echo admin
_EOF
chmod +x "${askpass}"
export SSH_ASKPASS="${askpass}"
export SSH_ASKPASS_REQUIRE='force'

# Create a temporary ssh config:
sshconfig=$(mktemp)
cat >"${sshconfig}" <<\_EOF
Host *
    User admin
    StrictHostKeyChecking no
    UserKnownHostsFile /dev/null
_EOF

# Install Command Line Tools and MacPorts:
ssh -F "${sshconfig}" "${vm_ip}" 'zsh -ls' <<\_EOF
set -eux

touch /tmp/.com.apple.dt.CommandLineTools.installondemand.in-progress
softwareupdate --list | \
  sed -n 's|.*Label: \(Command Line Tools .*\)|\1|p' | \
  xargs -I '{}' softwareupdate --install '{}'
rm /tmp/.com.apple.dt.CommandLineTools.installondemand.in-progress

# Get the URL for the latest MacPorts release for the current version of macOS
# (there should be an easier way to get it, but we could not find it):
macos_major_version=$(sw_vers -productVersion | cut -d. -f1)
macports_url=$(
  curl -s https://www.macports.org/install.php | \
    grep -o "http.*/MacPorts-.*-${macos_major_version}-[A-Z][a-z]\+\.pkg" | \
    head -1
)

curl -L "${macports_url}" -o macports.pkg
sudo installer -pkg macports.pkg -target /
rm -f macports.pkg
echo 'export PATH="/opt/local/bin:/opt/local/sbin:${PATH}"' >> "${HOME}/.zshenv"
_EOF

# Install the required software:
ssh -F "${sshconfig}" "${vm_ip}" 'zsh -ls' <<\_EOF
set -eux

# Install packages required for CI integration:
sudo port -N install \
  gitlab-runner

# Install building tools and YAC dependencies:
sudo port -N install \
  autoconf \
  automake \
  cmake \
  gcc14 \
  mpich-gcc14 \
  netcdf

# Install libfyaml, which is currently not available via MacPorts:
mkdir -p libfyaml
(
  cd libfyaml
  curl -L \
    https://github.com/pantoniou/libfyaml/releases/download/v0.8/libfyaml-0.8.tar.gz | \
      tar xz --strip-components=1
  ./configure --prefix=/opt/local
  make -j
  sudo make install
)
rm -rf libfyaml

# Select the compiler and MPI compiler wrappers:
sudo port select --set gcc mp-gcc14
sudo port select --set mpi mpich-gcc14-fortran
_EOF

# Shutdown the virtual machine (ignore the non-zero exit code):
ssh -F "${sshconfig}" "${vm_ip}" 'sudo shutdown -h now' || true

# Wait for the virtual machine to stop:
wait "${vm_pid}"
vm_pid=

# Push the image to the registry
# (see https://tart.run/integrations/vm-management/#registry-authorization):
export TART_REGISTRY_USERNAME=
export TART_REGISTRY_PASSWORD=
tart push "${vm_local_name}" "${vm_dest_name}"
