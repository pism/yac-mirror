#!/bin/sh

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: CC0-1.0

set -eu

script_dir=`echo "$0" | sed 's@[^/]*$@@'`

template_file="${script_dir}/macos.pkr.hcl"

local_image_name='yac-ci'
dest_image_name='registry.gitlab.dkrz.de/yac/yac-dev/macos:1'

set -x

packer init "${template_file}"
packer build \
  -var image_name="${local_image_name}" \
  -var macos_version='sequoia' \
  -var gcc_version='14' \
  -var fyaml_version='0.8' \
  "${template_file}"

# Push the image to the registry
# (see https://tart.run/integrations/vm-management/#registry-authorization):
export TART_REGISTRY_USERNAME=
export TART_REGISTRY_PASSWORD=
tart push "${local_image_name}" "${dest_image_name}"

# Delete the image, but ignore a possible failure:
tart delete "${local_image_name}" || true
