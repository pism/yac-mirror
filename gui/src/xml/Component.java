package xml;

import java.util.Map;

import xml.Dom.Schema;

public class Component {
	
	private Schema schema;
	
	private int id;
	private String name;
	private String model;
	private String simulated;
	
	/** TransientGridRef.id : TransientGridRef */
	private Map<Integer, TransientGridRef> transientGridRefs;
	
	/** Transient.id : Transient. Only for component.xsd */
	private Map<Integer, Transient> transients;
	
	/** Grid.id : Grid. Only for component.xsd */
	private Map<Integer, Grid> grids;
	
	/**
	 * Constructor creates a Component validating to component.xsd.
	 * 
	 * @param id
	 * @param name
	 * @param model
	 * @param simulated
	 * @param transientGridRefs
	 * @param transients
	 * @param grids
	 */
	public Component(int id, String name, String model, String simulated, 
			Map<Integer, TransientGridRef> transientGridRefs,
			Map<Integer, Transient> transients, Map<Integer, Grid> grids) {
		this.schema = Schema.COMPONENT;
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.transientGridRefs = transientGridRefs;
		this.transients = transients;
		this.grids = grids;
	}

	/**
	 * Constructor creates a Component validating to coupling.xsd.
	 * 
	 * @param id
	 * @param name
	 * @param model
	 * @param simulated
	 * @param timestep
	 * @param timestepUnit
	 * @param transientGridRefs
	 */
	public Component(int id, String name, String model, String simulated,
			Map<Integer, TransientGridRef> transientGridRefs) {
		this.schema = Schema.COUPLING;
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.transientGridRefs = transientGridRefs;
	}

	public Schema getSchema() {
		return schema;
	}

	public int getId() {
		return id;
	}

	public String getName() {
		return name;
	}

	public String getModel() {
		return model;
	}

	public String getSimulated() {
		return simulated;
	}

	public Map<Integer, TransientGridRef> getTransientGridRefs() {
		return transientGridRefs;
	}

	public Map<Integer, Transient> getTransients() {
		return transients;
	}

	public Map<Integer, Grid> getGrids() {
		return grids;
	}

}
