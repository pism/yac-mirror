#
# General Makefile of the YAC technical publication
#
##### User configurable options #####

MAKE        = make

### End User configurable options ###
#
default:
	$(MAKE) pdf
#
# Compte Rendu (short version as MPI-M report)
#
pdf:
	#pdflatex gui_manual_v1_3_0
	#bibtex  gui_manual_v1_3_0
	pdflatex gui_manual_v1_3_0
	pdflatex gui_manual_v1_3_0
	thumbpdf gui_manual_v1_3_0

	pdflatex gui_summary_design_specification_v1_3_0
	pdflatex gui_summary_design_specification_v1_3_0
#
# Make the DVI File
#
dvi: clean
	#latex  gui_manual_v1_3_0
	#bibtex gui_manual_v1_3_0
	latex gui_manual_v1_3_0
	latex gui_manual_v1_3_0

	latex gui_summary_design_specification_v1_3_0
#
# Make an ordinary PS File
#
ps: dvi
	dvips -o gui_manual_v1_3_0.ps gui_manual_v1_3_0
	dvips -o gui_spec_v1_3_0      gui_summary_design_specification_v1_3_0
#
# Clean PSMILe documentation directory
#
clean:
	rm -f *~
	rm -f *.aux
	rm -f *.bbl
	rm -f *.blg
	rm -f *.brf
	rm -f *.bib~?
	rm -f *.lof
	rm -f *.lot
	rm -f *.log
	rm -f *.out
	rm -f *.tpt
realclean: clean
	rm -f *.pdf
	rm -f *.dvi
	rm -f *.ps
