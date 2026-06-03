#!/usr/bin/env python3
# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import graphviz
from argparse import ArgumentParser, FileType, RawDescriptionHelpFormatter
import yaml

parser = ArgumentParser(description="""
Generates a graph plot from a coupling configuration.
This could for example be genreated by setting

debug:
  global_config:
    enddef: coupling_config_after_enddef.yaml

in the coupling.yaml.
""",
                        formatter_class=RawDescriptionHelpFormatter)
parser.add_argument("coupling_config", type=FileType("r"),
                    help="coupling config file in YAML format")
parser.add_argument("--show", action="store_true",
                    help="open the generated file after rendering.")
parser.add_argument("--outfile", type=str, default="coupling.svg",
                    help="output file path")

args = parser.parse_args()
config = yaml.safe_load(args.coupling_config)

dot = graphviz.Digraph(comment='Coupling')
dot.attr(rankdir='LR')

coupling = config["coupling"]

for comp in ({c["src_component"] for c in coupling} |
             {c["tgt_component"] for c in coupling}):
    dot.node(comp)


def get_edge_attr(field):
    if type(field) is str:
        return {"label": field}
    else:
        return {"taillabel": field["src"],
                "headlabel": field["tgt"]}


for c in coupling:
    dot.edge(c["src_component"], c["tgt_component"], **get_edge_attr(c["field"]))

dot.render(outfile=args.outfile, view=args.show)
