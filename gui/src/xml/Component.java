package xml;

import java.util.Map;

import xml.Dom.Schema;

public class Component {
	
	private Schema schema;
	
	private int id;
	private String name;
	private String model;
	private String simulated;
	
	/** TransientRef.id : TransientRef */
	private Map<Integer, TransientRef> transientRefs;
	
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
	 * @param transientRefs
	 * @param transients
	 * @param grids
	 */
	public Component(int id, String name, String model, String simulated, 
			Map<Integer, TransientRef> transientRefs,
			Map<Integer, Transient> transients, Map<Integer, Grid> grids) {
		this.schema = Schema.COMPONENT;
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.transientRefs = transientRefs;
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
	 * @param transientRefs
	 */
	public Component(int id, String name, String model, String simulated,
			Map<Integer, TransientRef> transientRefs) {
		this.schema = Schema.COUPLING;
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.transientRefs = transientRefs;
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

	public Map<Integer, TransientRef> getTransientRefs() {
		return transientRefs;
	}

	public Map<Integer, Transient> getTransients() {
		return transients;
	}

	public Map<Integer, Grid> getGrids() {
		return grids;
	}

}
