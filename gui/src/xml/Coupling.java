/**
 * @file Coupling.java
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

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;


/**
 * Java representation of &lt;coupling&gt; xml element as specified in
 * coupling.xsd.
 */
public class Coupling {
	
	private Map<Integer, Component> components;
	private Map<Integer, String> transients;
	private Map<Integer, String> grids;
	private List<Couple> couples;
	
	/**
	 * Standard constructor.
	 * 
	 * @param components list of Component representations
	 * @param transients list of transients, mapping ID to transient standard name
	 * @param grids list of grids, mapping ID to alias name
	 * @param couples list of Couple representations
	 */
	public Coupling(Map<Integer, Component> components,
			Map<Integer, String> transients, Map<Integer, String> grids,
			List<Couple> couples) {
		this.components = components;
		this.transients = transients;
		this.grids = grids;
		this.couples = couples;
	}
	
//	/**
//	 * Creates Coupling with the data of 2 Components. These 2 Components have 
//	 * to be representations of XML that validates against component.xsd.<br>
//	 * 
//	 * @param component1	Component with transients and grids
//	 * @param component2	Component with transients and grids
//	 */
//	public Coupling(Component component1, Component component2) {
//		components = new HashMap<Integer, Component>();
//		components.put(component1.getId(), component1);
//		components.put(component1.getId(), component2);
//		if (component1.getTransients() == null
//				|| component2.getTransients() == null
//				|| component1.getGrids() == null
//				|| component2.getGrids() == null) {
//			throw new Error("Components have to validate against component.xsd");
//		}
//		transients = new HashMap<Integer, String>();
//		transients.putAll(component1.getTransients());
//		transients.putAll(component2.getTransients());
//		grids = new HashMap<Integer, String>();
//		grids.putAll(component1.getGrids());
//		grids.putAll(component2.getGrids());
//		couples = new ArrayList<Couple>();
//		Couple emptyCouple = new Couple(component1.getId(), component2.getId());
//		couples.add(emptyCouple);
//	}

	public Map<Integer, Component> getComponents() {
		return components;
	}

	public Map<Integer, String> getTransients() {
		return transients;
	}

	public Map<Integer, String> getGrids() {
		return grids;
	}

	public void setTransients(Map<Integer, String> transients) {
		this.transients = transients;
	}

	public void setGrids(Map<Integer, String> grids) {
		this.grids = grids;
	}

	public List<Couple> getCouples() {
		return couples;
	}

	public void setComponents(Map<Integer, Component> components) {
		this.components = components;
	}

	public void setCouples(List<Couple> couples) {
		this.couples = couples;
	}
	
	public String toString() {
		StringBuilder builder = new StringBuilder();
		builder.append("[Coupling\n");
		builder.append("Components=\n");
		for (int key : components.keySet()) {
			Component component = components.get(key);
			builder.append(component.toString());
			builder.append("\n");
		}
		builder.append("Transients=\n");
		builder.append(transients);
		builder.append("\n");
		builder.append("Grids=\n");
		builder.append(grids);
		builder.append("\n");
		builder.append("Couples=\n");
		for (Couple couple : couples) {
			builder.append(couple.toString());
			builder.append("\n");
		}
		builder.append("]");
		return builder.toString();
	}
}
