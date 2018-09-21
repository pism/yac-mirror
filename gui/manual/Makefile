#
# Makefile for the YAC GUI manual
#
##### User configurable options #####

MAKE = make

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

	pdflatex gui_summary_design_specification
	pdflatex gui_summary_design_specification
#
# Clean GUI manual directory
#
clean:
	rm -f *~
	rm -f *.aux
	rm -f *.log
	rm -f *.out
realclean: clean
	rm -f *.pdf
