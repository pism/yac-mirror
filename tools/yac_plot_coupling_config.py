#!/usr/bin/env python3
# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# /// script
# requires-python = ">=3.9"
# dependencies = ["yaml", "graphviz"]
# ///

import graphviz
import yaml


def get_src_tgt(c):
    """Return (src_component, tgt_component) for a coupling entry.

    Supports both the explicit-key form (src_component / tgt_component) and
    the nested-dict form (source.component / target.component).
    Both sides may also be mixed (e.g. source: ... with tgt_component: ...).
    """
    if "source" in c:
        src = c["source"]["component"]
    else:
        src = c["src_component"]
    if "target" in c:
        tgt = c["target"]["component"]
    else:
        tgt = c["tgt_component"]
    return src, tgt


def iter_field_attrs(field):
    """Yield one graphviz edge-attribute dict per logical field.

    Handles all field forms described in the YAML configuration reference:
    - plain string:           field: SST
    - list of strings:        field: [TAUX, TAUY]
    - src/tgt dict:           field: {src: TAUX_out, tgt: TAUX_in}
    - mixed list:             field: [{src: TAUX_out, tgt: TAUX_in}, SST]
    """
    if isinstance(field, str):
        yield {"label": field}
    elif isinstance(field, list):
        for item in field:
            yield from iter_field_attrs(item)
    elif isinstance(field, dict):
        yield {"taillabel": field.get("src", ""),
               "headlabel": field.get("tgt", "")}


def build_graph(coupling):
    """Build and return a graphviz.Digraph from a coupling list."""
    dot = graphviz.Digraph(comment='Coupling')
    dot.attr(rankdir='LR')

    for comp in ({get_src_tgt(c)[0] for c in coupling} |
                 {get_src_tgt(c)[1] for c in coupling}):
        dot.node(comp)

    for c in coupling:
        src, tgt = get_src_tgt(c)
        for edge_attr in iter_field_attrs(c["field"]):
            dot.edge(src, tgt, **edge_attr)

    return dot


if __name__ == "__main__":
    from argparse import ArgumentParser, FileType, RawDescriptionHelpFormatter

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
    dot = build_graph(config["coupling"])
    dot.render(outfile=args.outfile, view=args.show)

