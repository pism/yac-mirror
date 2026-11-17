SUBDIRS = src grids

if ENABLE_MCI
if !EXTERNAL_MTIME
SUBDIRS += mtime
endif
endif ENABLE_MCI

if !EXTERNAL_LAPACK
SUBDIRS += clapack
endif

if ENABLE_PYTHON_BINDINGS
SUBDIRS += python
endif

if ENABLE_EXAMPLES
SUBDIRS += examples
endif

if ENABLE_TOOLS
SUBDIRS += tools
endif

SUBDIRS += tests

# Licenses for the automatically generated Autotools files:
extra_dist_licenses = \
    LICENSES/Autoconf-exception-generic.txt \
    LICENSES/Autoconf-exception-generic-3.0.txt \
    LICENSES/FSFUL.txt \
    LICENSES/FSFULLR.txt \
    LICENSES/FSFULLRWD.txt \
    LICENSES/GPL-2.0-or-later.txt \
    LICENSES/X11-distribute-modifications-variant.txt

EXTRA_DIST = \
    $(extra_dist_licenses) \
    AUTHORS.txt \
    LICENSES/Autoconf-exception-3.0.txt \
    LICENSES/BSD-3-Clause.txt \
    LICENSES/CC-BY-4.0.txt \
    LICENSES/CC0-1.0.txt \
    LICENSES/GPL-3.0-or-later.txt \
    LICENSES/MIT.txt \
    config/checkdoc \
    config/checksrc \
    input/couple_config_test.yaml \
    input/coupling_test.yaml \
    input/coupling_test2.yaml \
    input/coupling_test3_comp_a_comp_b.yaml \
    input/coupling_test3_comp_a_comp_c.yaml \
    input/coupling_test3_comp_a_intra.yaml \
    input/coupling_test3_comp_b_comp_c.yaml \
    input/coupling_test3_comp_b_intra.yaml \
    input/coupling_test3_comp_c_intra.yaml \
    input/coupling_test3_default_dble.yaml \
    input/coupling_test3_default_real.yaml \
    input/coupling_test3_default_c.yaml \
    input/coupling_test4.yaml \
    input/coupling_test5.yaml \
    input/coupling_test6.json \
    input/coupling_test6_local.yaml \
    input/coupling_test9.yaml \
    input/cube_10x10.csv \
    input/instance_test_1_1.yaml \
    input/instance_test_1_10.yaml \
    input/instance_test_1_2.yaml \
    input/instance_test_1_3.yaml \
    input/instance_test_1_4.yaml \
    input/instance_test_1_5.yaml \
    input/instance_test_1_6.yaml \
    input/instance_test_1_7.yaml \
    input/instance_test_1_8.yaml \
    input/instance_test_1_9.yaml \
    input/test_def_datetime.yaml

# Documentation that is installed next to the headers, so that it is
# available wherever YAC itself is: the index of the installed documentation,
# the documentation pages themselves, the sources of the examples they refer
# to, and the interface definitions that cannot be read in an installation.
#
# What is installed is listed in share/yac/installed_data.am, which
# CMakeLists.txt parses as well, so that the two build systems cannot
# disagree about it. That file is also where the rationale for each group
# lives; only the mapping onto installation directories is here.
#
# This has to stay here and has to stay unconditional:
#  - examples/ is dropped from SUBDIRS by --disable-examples, so a rule in
#    examples/Makefile.am would not run in an installation without them;
#  - the release tarball has to be creatable from a tree with every feature
#    disabled (test_levante_gcc_distcheck in .gitlab-ci.yml does exactly
#    that), so anything behind an if ENABLE_... could be missing from it.
#
# A _DATA primary strips the directory part of its entries, hence one
# directory variable per installation directory. Do not use nobase_, which
# would keep the source path (share/yac/, examples/...) in the installation.
# Nothing else under doc/ is distributed, so the dist_ prefix is also what
# puts the pages into the tarball.
include $(top_srcdir)/share/yac/installed_data.am

yacdatadir = $(datadir)/$(PACKAGE_TARNAME)
dist_yacdata_DATA = $(installed_data_files)

yacdatadocdir = $(yacdatadir)/doc
dist_yacdatadoc_DATA = $(installed_doc_pages)

yacdatadynamicconfigdir = $(yacdatadir)/examples/dynamic_config
dist_yacdatadynamicconfig_DATA = $(installed_example_dynamic_config)

# One directory variable per source directory of the coupling_layer
# example, because a _DATA primary strips the directory part of its entries
# and that example is installed with its directories intact.
yacdatacouplinglayerdir = $(yacdatadir)/examples/coupling_layer
dist_yacdatacouplinglayer_DATA = $(installed_example_coupling_layer)

yacdatacouplinglayercommondir = $(yacdatadir)/examples/coupling_layer/common
dist_yacdatacouplinglayercommon_DATA = \
    $(installed_example_coupling_layer_common)

yacdatacouplinglayeratmospheremodeldir = \
    $(yacdatadir)/examples/coupling_layer/atmosphere/model
dist_yacdatacouplinglayeratmospheremodel_DATA = \
    $(installed_example_coupling_layer_atmosphere_model)

yacdatacouplinglayeratmospherecouplingdir = \
    $(yacdatadir)/examples/coupling_layer/atmosphere/coupling
dist_yacdatacouplinglayeratmospherecoupling_DATA = \
    $(installed_example_coupling_layer_atmosphere_coupling)

yacdatacouplinglayeroceanmodeldir = \
    $(yacdatadir)/examples/coupling_layer/ocean/model
dist_yacdatacouplinglayeroceanmodel_DATA = \
    $(installed_example_coupling_layer_ocean_model)

yacdatacouplinglayeroceancouplingdir = \
    $(yacdatadir)/examples/coupling_layer/ocean/coupling
dist_yacdatacouplinglayeroceancoupling_DATA = \
    $(installed_example_coupling_layer_ocean_coupling)

yacdatacouplinglayerrivermodeldir = \
    $(yacdatadir)/examples/coupling_layer/river/model
dist_yacdatacouplinglayerrivermodel_DATA = \
    $(installed_example_coupling_layer_river_model)

yacdatacouplinglayerrivercouplingdir = \
    $(yacdatadir)/examples/coupling_layer/river/coupling
dist_yacdatacouplinglayerrivercoupling_DATA = \
    $(installed_example_coupling_layer_river_coupling)

yacdatacouplinglayerradiationdir = \
    $(yacdatadir)/examples/coupling_layer/radiation
dist_yacdatacouplinglayerradiation_DATA = \
    $(installed_example_coupling_layer_radiation)

yacdatacouplinglayerradiationmodeldir = \
    $(yacdatadir)/examples/coupling_layer/radiation/model
dist_yacdatacouplinglayerradiationmodel_DATA = \
    $(installed_example_coupling_layer_radiation_model)

yacdatacouplinglayerradiationcouplingdir = \
    $(yacdatadir)/examples/coupling_layer/radiation/coupling
dist_yacdatacouplinglayerradiationcoupling_DATA = \
    $(installed_example_coupling_layer_radiation_coupling)

yacdatacouplinglayeroutputdir = $(yacdatadir)/examples/coupling_layer/output
dist_yacdatacouplinglayeroutput_DATA = \
    $(installed_example_coupling_layer_output)

yacdatatoymlcouplingdir = $(yacdatadir)/examples/toy_ml_coupling
dist_yacdatatoymlcoupling_DATA = $(installed_example_toy_ml_coupling)

yacdatainterfacedir = $(yacdatadir)/interface
dist_yacdatainterface_DATA = $(installed_interface_files)

yacdatainputdir = $(yacdatadir)/input
dist_yacdatainput_DATA = $(installed_input_files)

# Fetch licenses for the automatically generated Autotools files:
$(extra_dist_licenses):
	@cmd="$(REUSE) download -o '$@' '`printf '%s\n' '$(@F)' | sed 's/\.[^.]*$$//'`' >/dev/null"; \
	if test -n '$(AM_V_GEN)'; then \
	  echo "  FETCH   " $@; \
	else \
	  echo "$$cmd"; \
	fi; \
	eval "$$cmd"

# We do not have a clean way to uninstall the Python bindings yet:
distuninstallcheck_listfiles = find . \( -name site-packages -o -name dist-packages \) -prune -o -type f -print
