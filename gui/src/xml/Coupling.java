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
	private List<Couple> couples;
	
	public Coupling(Map<Integer, Component> components,
			Map<Integer, Transient> transients, Map<Integer, Grid> grids,
			List<Couple> couples) {
		this.components = components;
		this.transients = transients;
		this.grids = grids;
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

	public List<Couple> getCouples() {
		return couples;
	}
	
}
