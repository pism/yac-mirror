package xml;

import java.util.HashMap;
import java.util.Map;

import util.Default;
import util.LittleHelper;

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

	/** "component1Id-component2Id" : Couple */
	private Map<String, Couple> couples;

	public Coupling() {
		components = new HashMap<Integer, Component>();
		transients = new HashMap<Integer, Transient>();
		grids = new HashMap<Integer, Grid>();
		dates = Default.DATES;
		timestepUnit = Default.TIMESTEP_UNIT;
		couples = new HashMap<String, Couple>();
	}

	public Coupling(Map<Integer, Component> components,
			Map<Integer, Transient> transients, Map<Integer, Grid> grids,
			Dates dates, TimestepUnit timestepUnit, Map<String, Couple> couples) {
		this.components = components;
		this.transients = transients;
		this.grids = grids;
		this.dates = dates;
		this.timestepUnit = timestepUnit;
		this.couples = couples;
	}
	
	public boolean isEmpty() {
		return (components.isEmpty() 
				&& transients.isEmpty() 
				&& grids.isEmpty()
				&& dates.equals(Default.DATES)
				&& timestepUnit == Default.TIMESTEP_UNIT 
				&& couples.isEmpty());
	}

	/**
	 * Adds given Component to the Coupling.
	 * 
	 * <p>
	 * The Component object will be added to this Coupling's 
	 * <code>Map&lt;Integer, Component&gt;</code>. If given Component already 
	 * exists (with equal ID), it will be overwritten. The Component's 
	 * transients and grids will be added to this Coupling's 
	 * <code>Map&lt;Integer, Transient&gt;</code> and 
	 * <code>Map&lt;Integer, Grid&gt;</code>, if they do not exist yet with 
	 * their respective transient standard name or alias name.
	 * 
	 * @param component	component to be added
	 */
	public void addComponent(Component component) {
		int id = component.getId();
		String name = component.getName();
		String model = component.getModel();
		String simulated = component.getSimulated();
		Map<Integer, TransientGridRef> transientGridRefs = component
				.getTransientGridRefs();
		Component toBeAdded = new Component(id, name, model, simulated,
				transientGridRefs);
		components.put(id, toBeAdded);

		for (Transient t : component.getTransients().values()) {
			String transientStandardName = t.getTransientStandardName();
			if (!transientsContain(transientStandardName)) {
				this.transients.put(this.transients.size() + 1, t);
			}
		}

		for (Grid g : component.getGrids().values()) {
			String aliasName = g.getAliasName();
			if (!gridsContain(aliasName)) {
				this.grids.put(this.grids.size() + 1, g);
			}
		}
	}

	public void addCouple(Couple couple) {
		int component1Id = couple.getComponent1Id();
		int component2Id = couple.getComponent2Id();
		couples.put(LittleHelper.createCoupleId(component1Id, component2Id),
				couple);
	}

	public Map<Integer, Component> getComponents() {
		return components;
	}

	/**
	 * @return transients as Map of <code>transientId:Transient</code>
	 */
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

	public Map<String, Couple> getCouples() {
		return couples;
	}

	/**
	 * @param components
	 *            the components to set
	 */
	public void setComponents(Map<Integer, Component> components) {
		this.components = components;
	}

	/**
	 * @param transients
	 *            the transients to set
	 */
	public void setTransients(Map<Integer, Transient> transients) {
		this.transients = transients;
	}

	/**
	 * @param grids
	 *            the grids to set
	 */
	public void setGrids(Map<Integer, Grid> grids) {
		this.grids = grids;
	}

	/**
	 * @param dates
	 *            the dates to set
	 */
	public void setDates(Dates dates) {
		this.dates = dates;
	}

	/**
	 * @param timestepUnit
	 *            the timestepUnit to set
	 */
	public void setTimestepUnit(TimestepUnit timestepUnit) {
		this.timestepUnit = timestepUnit;
	}

	public void setCouples(Map<String, Couple> couples) {
		this.couples = couples;
	}

	/* (non-Javadoc)
	 * @see java.lang.Object#hashCode()
	 */
	@Override
	public int hashCode() {
		final int prime = 31;
		int result = 1;
		result = prime * result
				+ ((components == null) ? 0 : components.hashCode());
		result = prime * result + ((couples == null) ? 0 : couples.hashCode());
		result = prime * result + ((dates == null) ? 0 : dates.hashCode());
		result = prime * result + ((grids == null) ? 0 : grids.hashCode());
		result = prime * result
				+ ((timestepUnit == null) ? 0 : timestepUnit.hashCode());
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
		if (!(obj instanceof Coupling)) {
			return false;
		}
		Coupling other = (Coupling) obj;
		if (components == null) {
			if (other.components != null) {
				return false;
			}
		} else if (!components.equals(other.components)) {
			return false;
		}
		if (couples == null) {
			if (other.couples != null) {
				return false;
			}
		} else if (!couples.equals(other.couples)) {
			return false;
		}
		if (dates == null) {
			if (other.dates != null) {
				return false;
			}
		} else if (!dates.equals(other.dates)) {
			return false;
		}
		if (grids == null) {
			if (other.grids != null) {
				return false;
			}
		} else if (!grids.equals(other.grids)) {
			return false;
		}
		if (timestepUnit != other.timestepUnit) {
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

	private boolean transientsContain(String transientStandardName) {
		for (Transient t : transients.values()) {
			if (t.getTransientStandardName().equals(transientStandardName)) {
				return true;
			}
		}
		return false;
	}

	private boolean gridsContain(String aliasName) {
		for (Grid g : grids.values()) {
			if (g.getAliasName().equals(aliasName)) {
				return true;
			}
		}
		return false;
	}
}
