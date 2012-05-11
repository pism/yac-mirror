/** @file mainpage.h

 @brief Brief Introduction to YAC

 $Header:$

*/

/** @mainpage

\image html yak_small.jpg

<h2>Autors</h2>

Moritz Hanke & Rene Redler

<h2>Copyright</h2>

Copyright 2010-2012 by DKRZ and MPI-M.

This software is provided for non-commercial use only.

<h2>License</h2>

<p>The use of YAC is hereby granted free of charge for an unlimited time,
provided the following rules are accepted and applied:</p>

<ol>
<li> You may use or modify this code for your own non-commercial and non violent purposes.
<li> The code may not be re-distributed without the consent of the authors.
<li> The copyright notice and statement of authorship must appear in all copies.
<li> You accept the warranty conditions (see Warranty).
<li> In case you intend to use the code commercially, we oblige you to sign an according license agreement with DKRZ and MPI-M.
</ol>

<h2>Warranty</h2>

<p>This code has been tested up to a certain level. Defects and weaknesses,
which may be included in the code, do not establish any warranties by the
authors.</p>

<p>The authors do not make any warranty, express or implied, or assume any
liability or responsibility for the use, acquisition or application of this
software.</p>

<h2>Rationale</h2>

<p>"A complete rewrite of legacy science software, with a specific
focus on clarity, can prove useful. It uncovers bugs, provide a
definitive statement of the underlying algorithm, lets scientists
easily pose and answer new research questions, makes it easier to
develop new visualizations and other interfaces, and makes the code
considerably more accessible to interested third parties and the
public."</p>

<p>[N. Barnes and D. Jones, 2011: Clear Climate Code: Rewriting Legacy
Science Software for Clarity. IEEE Software, Nov/Dec 2011, 36 - 42.]</p>

<p>The YAC development started as a pilot study to investigate the
coupling between unstructured meshes. Rather than implementing all
required functionality directly into an existing coupler like OASIS4
we decided to ground our effort on a light weight software
infrastructure. In order not to repeat the problems we encounter with
OASIS4 we stick to the following:</p>

<dl>
        <dt></dt>
        <dd>
        The information about the connectivity has to be provided by the user in all cases.<br />
        Grid points and elements of the halo have to be provided by the user.<br />
        Information about the process on which the halo points are located have to be provided by the user.<br />
        Only unstructured and fully regular grids are supported directly.<br />
        Internally, grid information and exchange fields are handled as double.<br />
        Fortran reals are converted to double precision before delivering it to the C world.<br />
        </dd>
    
</dl>

<h2>Software Design</h2>

<p>The coupling and associated tasks can be grouped into four different phases, the
initialisation and definition phase; the neighbourhood search and calculation of
interpolation weights; the data exchange; and the finalisation of the coupling.</p>

<p>In the initialisation phase the grids and coupling fields are defined by the user
via the user interfaces. The initialisation and definition phase is terminated with
a single command which at the same time invokes the neighbourhood search and
calculation of weights. The data exchange consists of pairs of calls to send and
receive routines while the end of the coupling is announced with a single finalising
call. On this abstract level we closely follow the OASIS4 paradigm with the side effect
of keeping the YAC Fortran user interface very similar to OASIS4.</p>

<p>In order to overcome some problems we encountered with the OASIS4 user interface
and the software design we took the freedom to deviate where needed from the OASIS4
specification. At the same time we use this development to get practical experience
with the git version control system, inline documentation like Doxygen, and autoconf
for the configuration management.</p>

<p>YAC is programmed in C, user interfaces to Fortran (prefix <em>yac_f</em>) and
C (prefix <em>yac_c</em>) are available. The Fortran interface is provided using
the <em>cfortran.h</em> or, as an option, via the ISO-C standard.</p>

<dl>
   <dt style="text-decoration: underline;">C User Interface in interface.h</dt>
   <br />
   <dd>
        yac_cinit<br />
        yac_cdef_subdomain<br />
        yac_cconnect_subdomains<br />
        yac_cdef_points<br />
        yac_cdef_elements<br />
        yac_cdef_mask<br />
        yac_cdef_field<br />
        yac_csearch<br />
        yac_cput<br />
        yac_cget<br />
        yac_cfinalize<br />
        </dd>
</dl>

<dl>
   <dt style="text-decoration: underline;">Fortran User Interface in finterface.F90</dt>
   <br />
   <dd>
        yac_finit<br />
        yac_fdef_subdomain<br />
        yac_fconnect_subdomains<br />
        yac_fdef_points<br />
        yac_fdef_elements<br />
        yac_fdef_mask<br />
        yac_fdef_field<br />
        yac_fsearch<br />
        yac_fput<br />
        yac_fget<br />
        yac_ffinalize<br />
        </dd>
</dl>

The user interface is detailed in the Doxygen documentation which is not repeated here.
Rather we provide a brief explanation of the vocabulary that we use in the code which
may also help to understand to basic concept behind YAC and how to implement the user
interface in the application code.

<h2>Glossary</h2>

<dl>
        <dt>grid</dt>
        <dd>an abstract entity under which all relevant information of one subdomain is collected.</dd>
</dl>

<dl>
        <dt>domain</dt>
        <dd>the complete compute domain on a process</dd>
</dl>

<dl>
        <dt>subdomain</dt>
        <dd>a domain may consist of a number of subdomains. Each subdomain is described
            with a call to def_subdomain, follwowed by def_elements and def_points.</dd>
</dl>

<dt><dl>
        <dt>points</dt>
        <dd>geographical positions where physical quantities are located</dd>
</dl>
</dt>

<dt><dl>
        <dt>elements</dt>
        <dd>or cells, can be considered as the control volume around a point.</dd>
</dl>
</dt>

*/
