package xml;

import java.util.List;
import java.util.Map;

/**
 * Java representation of &lt;coupling&gt; element, according to coupling.xsd.
 */
public class Coupling {
	
	private List<Component> components;
	private Map<Integer, String> transients;
	private Map<Integer, String> grids;
	private List<Couple> couples;
	
	public Coupling(List<Component> components,
			Map<Integer, String> transients, Map<Integer, String> grids,
			List<Couple> couples) {
		this.components = components;
		this.transients = transients;
		this.grids = grids;
		this.couples = couples;
	}

	public List<Component> getComponents() {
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

	public void setComponents(List<Component> components) {
		this.components = components;
	}

	public void setCouples(List<Couple> couples) {
		this.couples = couples;
	}
	
	public String toString() {
		StringBuilder builder = new StringBuilder();
		builder.append("[Coupling\n");
		builder.append("Components=\n");
		for (Component component : components) {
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
