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
	private List<Couple> couples;
	
	public Coupling() {}
	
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
	
}
