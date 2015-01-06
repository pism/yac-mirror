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
	#pdflatex cr2015_02_01_cimd_no6_doc
	#bibtex   cr2015_02_01_cimd_no6_doc
	pdflatex cr2015_02_01_cimd_no6_doc
	pdflatex cr2015_02_01_cimd_no6_doc
	thumbpdf cr2015_02_01_cimd_no6_doc
#
# Make the DVI File
#
dvi: clean
	#latex  cr2015_02_01_cimd_no6_doc
	#bibtex cr2015_02_01_cimd_no6_doc
	latex  cr2015_02_01_cimd_no6_doc
	latex  cr2015_02_01_cimd_no6_doc
#
# Make an ordinary PS File
#
ps: dvi
	dvips -o cr2015_02_01_cimd_no6_doc.ps cr2015_02_01_cimd_no6_doc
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
