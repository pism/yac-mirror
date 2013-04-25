package xml;

import java.util.List;
import java.util.Map;

public class Coupling {

	/** componentId : Component */
	private Map<Integer, Component> components;
	
	/** transientId : Transient */
	private Map<Integer, Transient> transients;
	
	/** gridId : Grid */
	private Map<Integer, Grid> grids;
	
	private Dates dates;
	
	private String timestepUnit;
	
	/** for now only 1 element */
	private List<Couple> couples;
	
//	public Coupling() {}
	
	public Coupling(Map<Integer, Component> components,
			Map<Integer, Transient> transients, Map<Integer, Grid> grids,
			Dates dates, String timestepUnit, List<Couple> couples) {
		this.components = components;
		this.transients = transients;
		this.grids = grids;
		this.dates = dates;
		this.timestepUnit = timestepUnit;
		this.couples = couples;
	}
	
	public void addComponent(Component component) {
		int id = component.getId();
		String name = component.getName();
		String model = component.getModel();
		String simulated = component.getSimulated();
		Map<Integer, TransientRef> transientRefs = component.getTransientRefs();
		Map<Integer, Transient> transients = component.getTransients();
		Map<Integer, Grid> grids = component.getGrids();
		Component toBeAdded = new Component(id, name, model, simulated, 
				transientRefs);
		components.put(id, toBeAdded);
		this.transients.putAll(transients);
		this.grids.putAll(grids);
	}

	public Map<Integer, Component> getComponents() {
		return components;
	}

	public Map<Integer, Transient> getTransients() {
		return transients;
	}

	public Map<Integer, Grid> getGrids() {
		return grids;
	}
	
	public Dates getDates() {
		return dates;
	}
	
	public String getTimestepUnit() {
		return timestepUnit;
	}

	public List<Couple> getCouples() {
		return couples;
	}
	
	public void setCouples(List<Couple> couples) {
		this.couples = couples;
	}
}
