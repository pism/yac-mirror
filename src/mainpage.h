/** @file mainpage.h

 @brief Brief Introduction to YAC

 $Header:$

*/

/** @mainpage

\image html yak_small.jpg

<h2>Autors</h2>

Moritz Hanke & Rene Redler

<h2>Rationale</h2>

<p>The YAC development started as a pilot study to investigate the coupling
between unstructured meshes. Rather than implementing all required functionality
directly into an existing coupler like OASIS4 we decided to ground our effort on a
light weight software infrastructure. In order not to repeat the problems we
encounter with OASIS4 we stick to the following:</p>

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
   <dt><span style="text-decoration: underline;">C User Interface</span></dt>
   <br />
   <dd>
        <a href="files.html">yac_cinit</a><br />
        <a href="files.html">yac_cdef_subdomain</a><br />
        <a href="files.html">yac_cdef_points</a><br />
        <a href="files.html">yac_cdef_elements</a><br />
        <a href="files.html">yac_cdef_mask</a><br />
        <a href="files.html">yac_cdef_field</a><br />
        <a href="files.html">yac_csearch</a><br />
        <a href="files.html">yac_cput</a><br />
        <a href="files.html">yac_cget</a><br />
        <a href="files.html">yac_cfinalize</a><br />
        </dd>
</dl>

<dl>
   <dt><span style="text-decoration: underline;">Fortran User Interface</span></dt>
   <br />
   <dd>
        <a href="files.html">yac_finit</a><br />
        <a href="files.html">yac_cfef_subdomain</a><br />
        <a href="files.html">yac_fdef_points</a><br />
        <a href="files.html">yac_fdef_elements</a><br />
        <a href="files.html">yac_fdef_mask</a><br />
        <a href="files.html">yac_fdef_field</a><br />
        <a href="files.html">yac_fsearch</a><br />
        <a href="files.html">yac_fput</a><br />
        <a href="files.html">yac_fget</a><br />
        <a href="files.html">yac_ffinalize</a><br />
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
