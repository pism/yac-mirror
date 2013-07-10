package xml;

import java.util.List;
import java.util.Map;

/**
 * Java representation of &lt;coupling&gt; element.
 * 
 * @author Teresa Holfeld, teresa.holfeld@zmaw.de
 */
public class Coupling {

	/** componentId : Component */
	private Map<Integer, Component> components;
	
	/** transientId : Transient */
	private Map<Integer, Transient> transients;
	
	/** gridId : Grid */
	private Map<Integer, Grid> grids;
	
	private Dates dates;
	
	private TimestepUnit timestepUnit;
	
	/** for now only 1 element */
	private List<Couple> couples;
	
//	public Coupling() {}
	
	public Coupling(Map<Integer, Component> components,
			Map<Integer, Transient> transients, Map<Integer, Grid> grids,
			Dates dates, TimestepUnit timestepUnit, List<Couple> couples) {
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
		Map<Integer, TransientGridRef> transientGridRefs = component.getTransientRefs();
		Map<Integer, Transient> transients = component.getTransients();
		Map<Integer, Grid> grids = component.getGrids();
		Component toBeAdded = new Component(id, name, model, simulated, 
				transientGridRefs);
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
	
	public TimestepUnit getTimestepUnit() {
		return timestepUnit;
	}

	public List<Couple> getCouples() {
		return couples;
	}
	
	public void setCouples(List<Couple> couples) {
		this.couples = couples;
	}
}
