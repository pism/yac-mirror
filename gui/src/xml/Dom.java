/**
 * @file Dom.java
 *
 * @copyright Copyright  (C)  2013 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/>.
 */

package xml;

/**
 * String constants for &lt;coupling&gt; and &lt;component&gt; xml Java 
 * representations.<br>
 *
 * Element names and attribtue names according to coupling.xsd and 
 * component.xsd.
 */
public class Dom {

	public static final String COUPLING = "coupling";
	public static final String COMPONENTS = "components";
	public static final String TRANSIENTS = "transients";
	public static final String TRANSIENT_REFS = "transient_refs";
	public static final String GRIDS = "grids";
	public static final String COUPLES = "couples";
	public static final String COMPONENT = "component";
	public static final String ID = "id";
	public static final String NAME = "name";
	public static final String MODEL = "model";
	public static final String SIMULATED = "simulated";
	public static final String TIMESTEP = "timestep";
	public static final String TRANSIENT = "transient";
	public static final String TRANSIENT_REF = "transient_ref";
	public static final String GRID = "grid";
	public static final String COUPLE = "couple";
	public static final String COMPONENT1 = "component1";
	public static final String COMPONENT2 = "component2";
	public static final String TRANSIENT_COUPLE = "transient_couple";
	public static final String SOURCE = "source";
	public static final String TARGET = "target";
	public static final String COUPLING_PERIOD = "coupling_period";
	public static final String LAG = "lag";
	public static final String INTERPOLATION_REQUIREMENTS = "interpolation_requirements";
	public static final String INTERPOLATION = "interpolation";
	public static final String MASK_VALUE = "mask_value";
	public static final String DEBUG_MODE = "debug_mode";
	public static final String ENFORCE_WRITE_RESTART = "enforce_write_restart";
	
	public class Attribute {
		public static final String ID = "id";
		public static final String UNIT = "unit";
		public static final String ID_REF = "id_ref";
		public static final String USES_GRID = "uses_grid";
		public static final String TRANSIENT_STANDARD_NAME = "transient_standard_name";
		public static final String ALIAS_NAME = "alias_name";
		public static final String COMPONENT_ID = "component_id";
		public static final String TRANSIENT_ID = "transient_id";
		public static final String COMPONENT_REF = "component_ref";
		public static final String OPERATION = "operation";
		public static final String INTERPOLATION_DONE_BY = "interpolation_done_by";
		public static final String METHOD = "method";
		public static final String OUTPUT_DONE_BY = "output_done_by";
		public static final String BEFORE_INTERPOLATION = "before_interpolation";
	}
	
	public class Default {
		public static final String TIMESTEP = "10";
		public static final String TIMESTEP_ATTR_UNIT = "nbr_secs";
		public static final String LAG = "60";
		public static final String LAG_UNIT = "nbr_secs";
		public static final String COUPLING_PERIOD = "60";
		public static final String COUPLING_PERIOD_UNIT = "nbr_secs";
		public static final String COUPLING_OPERATION = "average";
		public static final String DEBUG_OUTPUT_DONE_BY = "source";
	}
	
	/**
	 * Dom can either satisfy coupling.xsd or component.xsd.
	 */
	public enum Schema {
		COUPLING, COMPONENT
	}

}
