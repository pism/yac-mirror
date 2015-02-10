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
	#pdflatex cr2015_02_10_cimd_no6
	#bibtex   cr2015_02_10_cimd_no6
	pdflatex cr2015_02_10_cimd_no6
	pdflatex cr2015_02_10_cimd_no6
	thumbpdf cr2015_02_10_cimd_no6
#
# Make the DVI File
#
dvi: clean
	#latex  cr2015_02_10_cimd_no6
	#bibtex cr2015_02_10_cimd_no6
	latex  cr2015_02_10_cimd_no6
	latex  cr2015_02_10_cimd_no6
#
# Make an ordinary PS File
#
ps: dvi
	dvips -o cr2015_02_101_cimd_no6.ps cr2015_02_10_cimd_no6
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
