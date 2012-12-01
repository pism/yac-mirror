/**
 * @file Component.java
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

import java.util.Map;

/**
 * Java representation of &lt;component&gt; xml element as specified in
 * <li>coupling.xsd</li>
 * <li>component.xsd</li>
 * 
 * <br>
 * Each representation can be created by using the corresponding constructor.
 */
public class Component {

	// TODO consistency: String OR int at id and timestep
	private String id;
	private String name;
	private String model;
	private String simulated;
	private int timestep;
	private String timestepUnit;
	private Map<Integer, String> transients;
	private Map<Integer, Integer> transientGridRefs;
	private Map<Integer, String> grids;
	
	/**
	 * Creates representation of &lt;component&gt; xml element as specified in
	 * component.xsd.
	 * 
	 * @param id			text content of &lt;id&gt; element
	 * @param name			text content of &lt;name&gt; element
	 * @param model			text content of &lt;model&gt; element
	 * @param simulated		text content of &lt;simulated&gt; element
	 * @param transients	mapped values of attributes 'id' and 'transient_standard_name' of &lt;transient&gt; elements
	 * @param grids			mapped values of 'id' attribute and text content of &lt;grid&gt; elements
	 */
	public Component(String id, String name, String model, String simulated, 
			Map<Integer, Integer> transientRefs, 
			Map<Integer, String> transients, Map<Integer, String> grids) {
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.transientGridRefs = transientRefs;
		this.transients = transients;
		this.grids = grids;
	}
	
	/**
	 * Creates representation of &lt;component&gt; xml element as specified in
	 * coupling.xsd.
	 * 
	 * @param id				value of attribute 'id' of &lt;component&gt; element
	 * @param name				text content of &lt;name&gt; element
	 * @param model				text content of &lt;model&gt; element
	 * @param simulated			text content of &lt;simulated&gt; element
	 * @param timestep			text content of &lt;timestep&gt; element
	 * @param timestepUnit		value of attribute 'unit' of &lt;timestep&gt; element
	 * @param transientGridRefs	mapped values of attributes 'id_ref' and 'uses_grid' of &lt;transient&gt; element
	 */
	public Component(String id, String name, String model, String simulated, 
			int timestep, String timestepUnit, 
			Map<Integer, Integer> transientRefs) {
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.timestep = timestep;
		this.timestepUnit = timestepUnit;
		this.transientGridRefs = transientRefs;
	}

	public String getId() {
		return id;
	}

	public void setId(String id) {
		this.id = id;
	}

	public String getName() {
		return name;
	}

	public void setName(String name) {
		this.name = name;
	}

	public String getModel() {
		return model;
	}

	public void setModel(String model) {
		this.model = model;
	}

	public String getSimulated() {
		return simulated;
	}

	public void setSimulated(String simulated) {
		this.simulated = simulated;
	}

	public int getTimestep() {
		return timestep;
	}

	public void setTimestep(int timestep) {
		this.timestep = timestep;
	}

	public String getTimestepUnit() {
		return timestepUnit;
	}

	public void setTimestepUnit(String timestepUnit) {
		this.timestepUnit = timestepUnit;
	}

	public Map<Integer, String> getTransients() {
		return transients;
	}

	public void setTransients(Map<Integer, String> transients) {
		this.transients = transients;
	}
	
	public Map<Integer, Integer> getTransientRefs() {
		return transientGridRefs;
	}
	
	public void setTransientRefs(Map<Integer, Integer> transientRefs) {
		this.transientGridRefs = transientRefs;
	}

	public Map<Integer, String> getGrids() {
		return grids;
	}

	public void setGrids(Map<Integer, String> grids) {
		this.grids = grids;
	}
	
	@Override
	public String toString() {
		StringBuilder builder = new StringBuilder();
		builder.append("[Component id='");
		builder.append(id);
		builder.append("'\n");
		builder.append("name='");
		builder.append(name);
		builder.append("'\n");
		builder.append("model='");
		builder.append(model);
		builder.append("'\n");
		builder.append("simulated='");
		builder.append(simulated);
		builder.append("'\n");
		builder.append("timestep='");
		builder.append(timestep);
		builder.append("'\n");
		builder.append("timestepUnit='");
		builder.append(timestepUnit);
		builder.append("'\n");
		builder.append("transients='");
		builder.append(transients);
		builder.append("'\n");
		builder.append("transientRefs='");
		builder.append(transientGridRefs);
		builder.append("'\n");
		builder.append("grids='");
		builder.append(grids);
		builder.append("'\n");
		builder.append("]");
		return builder.toString();
	}
}
