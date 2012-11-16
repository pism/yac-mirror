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

public class Component {

	private String id;
	private String name;
	private String model;
	private String simulated;
	private int timestep;
	private String timestepUnit;
	private Map<Integer, String> transients;
	private Map<Integer, Integer> transientRefs;
	private Map<Integer, String> grids;
	
	public Component(String id, String name, String model, String simulated, 
			Map<Integer, String> transients, Map<Integer, String> grids) {
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.transients = transients;
		this.grids = grids;
	}
	
	public Component(String id, String name, String model, String simulated, 
			int timestep, String timestepUnit, 
			Map<Integer, Integer> transientRefs) {
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.timestep = timestep;
		this.timestepUnit = timestepUnit;
		this.transientRefs = transientRefs;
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
		return transientRefs;
	}
	
	public void setTransientRefs(Map<Integer, Integer> transientRefs) {
		this.transientRefs = transientRefs;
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
		builder.append(transientRefs);
		builder.append("'\n");
		builder.append("grids='");
		builder.append(grids);
		builder.append("'\n");
		builder.append("]");
		return builder.toString();
	}
}
