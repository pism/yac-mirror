package de.mpg.mpimet.yacgui.xml;

import java.util.Comparator;
import java.util.Map;

import de.mpg.mpimet.yacgui.xml.Dom.Schema;

/**
 * Java representation of {@code <component>} xml element.
 * 
 * @author Maxim Yastremsky
 *
 */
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
	 * Compares two Component by their id value.
	 */
	public static Comparator<Component> idComparator = new Comparator<Component>() {
		@Override
		public int compare(Component component1, Component component2) {
			return (component1.id - component2.id);
		}
	};
	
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

	/* (non-Javadoc)
	 * @see java.lang.Object#hashCode()
	 */
	@Override
	public int hashCode() {
		final int prime = 31;
		int result = 1;
		result = prime * result + ((grids == null) ? 0 : grids.hashCode());
		result = prime * result + id;
		result = prime * result + ((model == null) ? 0 : model.hashCode());
		result = prime * result + ((name == null) ? 0 : name.hashCode());
		result = prime * result + ((schema == null) ? 0 : schema.hashCode());
		result = prime * result
				+ ((simulated == null) ? 0 : simulated.hashCode());
		result = prime
				* result
				+ ((transientGridRefs == null) ? 0 : transientGridRefs
						.hashCode());
		result = prime * result
				+ ((transients == null) ? 0 : transients.hashCode());
		return result;
	}

	/* (non-Javadoc)
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	@Override
	public boolean equals(Object obj) {
		if (this == obj) {
			return true;
		}
		if (obj == null) {
			return false;
		}
		if (!(obj instanceof Component)) {
			return false;
		}
		Component other = (Component) obj;
		if (grids == null) {
			if (other.grids != null) {
				return false;
			}
		} else if (!grids.equals(other.grids)) {
			return false;
		}
		if (id != other.id) {
			return false;
		}
		if (model == null) {
			if (other.model != null) {
				return false;
			}
		} else if (!model.equals(other.model)) {
			return false;
		}
		if (name == null) {
			if (other.name != null) {
				return false;
			}
		} else if (!name.equals(other.name)) {
			return false;
		}
		if (schema != other.schema) {
			return false;
		}
		if (simulated == null) {
			if (other.simulated != null) {
				return false;
			}
		} else if (!simulated.equals(other.simulated)) {
			return false;
		}
		if (transientGridRefs == null) {
			if (other.transientGridRefs != null) {
				return false;
			}
		} else if (!transientGridRefs.equals(other.transientGridRefs)) {
			return false;
		}
		if (transients == null) {
			if (other.transients != null) {
				return false;
			}
		} else if (!transients.equals(other.transients)) {
			return false;
		}
		return true;
	}

}
