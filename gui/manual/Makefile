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
	pdflatex gui_manual
	pdflatex gui_manual
	thumbpdf gui_manual

	pdflatex gui_summary_design_specification
	pdflatex gui_summary_design_specification
#
# Make the DVI File
#
dvi: clean
	latex gui_manual
	latex gui_manual

	latex gui_summary_design_specification
#
# Make an ordinary PS File
#
ps: dvi
	dvips -o gui_manual.ps gui_manual
	dvips -o gui_spec      gui_summary_design_specification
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
