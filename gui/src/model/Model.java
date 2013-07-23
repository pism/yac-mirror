package model;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import util.Align;
import util.ConsoleErrorHandler;
import xml.Component;
import xml.Couple;
import xml.Coupling;
import xml.Grid;
import xml.Transient;
import xml.TransientCouple;
import xml.TransientGridRef;

public class Model {

	private static final int NONE = -1;

	private class Half {
		private Component component;
		private List<String> transientStandardNames;
		private List<String> gridNames;
		private int lastSelectedTransientPanelIndex;

		public Half() {
			lastSelectedTransientPanelIndex = NONE;
			transientStandardNames = new ArrayList<String>();
			gridNames = new ArrayList<String>();
		}
	}

	private Half left;
	private Half right;

	private Coupling coupling;

	// TODO weg -> alles in coupling
	private Map<Integer, Transient> transients;
	private Map<Integer, Grid> grids;
	private List<Connection> connections;

	public Model() {
		left = new Half();
		right = new Half();
		coupling = new Coupling();
		
		transients = new HashMap<Integer, Transient>();
		grids = new HashMap<Integer, Grid>();
		connections = new ArrayList<Connection>();
	}

	public void loadComponent(Component component, Align align) {
		// will existing component be overwritten?
		checkComponentOverwrite(align);

		// create and set up Half
		Half half = new Half();
		half.component = component;

		// TODO weg damit -> will be in couple
		Map<Integer, Transient> componentTransients = component.getTransients();
		Map<Integer, Grid> componentGrids = component.getGrids();
		Map<Integer, TransientGridRef> transientGridRefs = component
				.getTransientRefs();

		for (Integer index : transientGridRefs.keySet()) {
			TransientGridRef ref = transientGridRefs.get(index);
			int transientId = ref.getTransientRef();
			int gridId = ref.getGridRef();
			String transientStandardName = componentTransients.get(transientId)
					.getTransientStandardName();
			String gridName = componentGrids.get(gridId).getAliasName();
			half.transientStandardNames.add(transientStandardName);
			half.gridNames.add(gridName);
		}

		for (Integer id : componentTransients.keySet()) {
			Transient componentTransient = componentTransients.get(id);
			// check if we will override an existing Transient
			if (transients.get(id) != null
					&& !transients.get(id).equals(componentTransient)) {
				ConsoleErrorHandler.warning("Overriding existing Transient.");
			}
			// put into transients map
			transients.put(id, componentTransient);
		}

		for (Integer id : componentGrids.keySet()) {
			Grid componentGrid = componentGrids.get(id);
			// check if we will override an existing Grid
			if (grids.get(id) != null && !grids.get(id).equals(componentGrid)) {
				ConsoleErrorHandler.warning("Overriding existing Grid.");
			}
			grids.put(id, componentGrid);
		}

		setHalf(align, half);
	}

	/**
	 * Gathers all data from component of each align (LEFT and RIGHT), and
	 * merges it into a new couple.
	 * 
	 * <p>
	 * This function will be called by GuiController. It is assumed that, at the
	 * time this function is called, both sides (align LEFT and RIGHT) have
	 * components loaded.
	 */
	public void loadCouple() {
		checkBothComponentsLoaded();
		int component1Id = left.component.getId();
		int component2Id = right.component.getId();
		List<TransientCouple> transientCouples = 
				new ArrayList<TransientCouple>();
		couple = new Couple(component1Id, component2Id, transientCouples);
	}

	public void loadCoupling(Coupling coupling) {
		// TODO load data into coupling
		Couple couple = coupling.getCouples().get(0);
		int component1Id = couple.getComponent1Id();
		int component2Id = couple.getComponent2Id();
		Component component1 = coupling.getComponents().get(component1Id);
		Component component2 = coupling.getComponents().get(component2Id);
		left.component = component1;
		right.component = component2;
		transients = coupling.getTransients();
		grids = coupling.getGrids();
		left.transientStandardNames = getTransientStandardNames(component1,
				transients);
		right.transientStandardNames = getTransientStandardNames(component2,
				transients);
	}

	public int getSize(Align align) {
		return getHalf(align).transientStandardNames.size();
	}

	public int getComponentId(Align align) {
		return getHalf(align).component.getId();
	}

	public String getComponentName(Align align) {
		return getHalf(align).component.getName();
	}

	public String getComponentModel(Align align) {
		return getHalf(align).component.getModel();
	}

	public String getComponentSimulated(Align align) {
		return getHalf(align).component.getSimulated();
	}

	public List<String> getTransientStandardNames(Align align) {
		return getHalf(align).transientStandardNames;
	}

	public boolean hasSeveral(Align align, String transientStandardName) {
		int number = 0;
		for (String name : getHalf(align).transientStandardNames) {
			if (name.equals(transientStandardName)) {
				++number;
			}
		}
		return (number > 1);
	}

	public List<String> getGridNames(Align align) {
		return getHalf(align).gridNames;
	}

	public String getTransientStandardName(Align align, int index) {
		return getHalf(align).transientStandardNames.get(index);
	}

	public String getGridName(Align align, int index) {
		return getHalf(align).gridNames.get(index);
	}

	public Map<Integer, TransientGridRef> getComponentTransientRefs(Align align) {
		return getHalf(align).component.getTransientRefs();
	}

	public Map<Integer, Transient> getTransients() {
		return transients;
	}

	public Map<Integer, Grid> getGrids() {
		return grids;
	}

	public boolean hasLastSelectedTransient(Align align) {
		return (getHalf(align).lastSelectedTransientPanelIndex > NONE);
	}

	public int getLastSelectedTransientPanelIndex(Align align) {
		return getHalf(align).lastSelectedTransientPanelIndex;
	}

	public void setLastSelectedTransientPanelIndex(Align align, int index) {
		getHalf(align).lastSelectedTransientPanelIndex = index;
	}

	public void resetLastSelectedTransientPanelIndex(Align align) {
		getHalf(align).lastSelectedTransientPanelIndex = NONE;
	}

	public boolean isConnected(Align align, int index) {
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				return true;
			} else if (connection.getTargetAlign() == align
					&& connection.containsAsTarget(index)) {
				return true;
			}
		}
		return false;
	}

	public boolean isSource(Align align, int index) {
		if (!isConnected(align, index)) {
			return false;
		}
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				return true;
			}
		}
		return false;
	}

	public Connection getConnection(Align align, int index) {
		if (!isConnected(align, index)) {
			return null;
		}
		Connection connected = null;
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				return connection;
			} else if (connection.getTargetAlign() == align
					&& connection.containsAsTarget(index)) {
				return connection;
			}
		}
		return connected;
	}

	public Connection setConnection(Align align, int index) {
		int otherIndex = getHalf(align.getOther()).lastSelectedTransientPanelIndex;
		if (otherIndex == NONE) {
			throw new Error("Cannot create connection.");
		}
		// new Connection from there (has been selected first) to here
		Connection connection = new Connection(align.getOther(), otherIndex,
				index);
		connections.add(connection);
		return connection;
	}

	public void removeConnection(Align align, int index) {
		List<Connection> toBeRemoved = new ArrayList<Connection>();
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				toBeRemoved.add(connection);
			} else if (connection.getTargetAlign() == align
					&& connection.containsAsTarget(index)) {
				toBeRemoved.add(connection);
			}
		}
		if (!toBeRemoved.isEmpty()) {
			connections.removeAll(toBeRemoved);
		}
	}

	// TODO Dummies. replace by Coupling
	private Map<String[], List<String>> coupleInterpolations;
	private Map<String[], List<String>> coupleTimingData;

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, List<String> interpolations) {
		if (coupleInterpolations == null) {
			coupleInterpolations = new HashMap<String[], List<String>>();
		}
		String[] id = new String[] { transientStandardName, grid1, grid2 };
		coupleInterpolations.put(id, interpolations);

		// TODO use Coupling for saving information
	}

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, int sourceTimestep, int targetTimestep,
			int couplingPeriod, String operation, int lag) {
		if (coupleTimingData == null) {
			coupleTimingData = new HashMap<String[], List<String>>();
		}
		String[] id = new String[] { transientStandardName, grid1, grid2 };
		List<String> timingData = new ArrayList<String>();

		// TODO use Coupling for saving information
	}

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, double maskValue, String outputDoneBy,
			boolean beforeInterpolation, boolean enforceWriteRestart) {
		// TODO
	}

	/**
	 * Checks if component exists at given Align. If yes, a warning will be
	 * printed by ConsoleErrorHandler.
	 * 
	 * @param align 	the side to check (LEFT or RIGHT)
	 */
	private void checkComponentOverwrite(Align align) {
		if (getHalf(align).component != null) {
			ConsoleErrorHandler.warning("Overriding existing Component.");
		}
	}
	
	/**
	 * Checks if both components (align LEFT and RIGHT) are loaded, i.e. if 
	 * both Half left and Half right have a component member.
	 * 
	 * @throws Error
	 */
	private void checkBothComponentsLoaded() {
		if (left.component == null || right.component == null) {
			throw new Error("Not both components are loaded");
		}
	}

	private Half getHalf(Align align) {
		if (align.isLeft()) {
			return left;
		}
		return right;
	}

	private void setHalf(Align align, Half half) {
		if (align.isLeft()) {
			left = half;
		} else {
			right = half;
		}
	}

	private static List<String> getTransientStandardNames(Component component,
			Map<Integer, Transient> transients) {
		List<String> transientStandardNames = new ArrayList<String>();
		Map<Integer, TransientGridRef> transientGridRefs = component
				.getTransientRefs();
		for (int i = 0; i < transientGridRefs.size(); i++) {
			TransientGridRef transientGridRef = transientGridRefs.get(i);
			String transientStandardName = transients.get(
					transientGridRef.getTransientRef())
					.getTransientStandardName();
			transientStandardNames.add(i, transientStandardName);
		}
		return transientStandardNames;
	}

}
