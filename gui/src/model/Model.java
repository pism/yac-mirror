package model;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import util.Align;
import util.ConsoleErrorHandler;
import util.LittleHelper;
import xml.Component;
import xml.Couple;
import xml.Coupling;
import xml.Grid;
import xml.TimestepUnit;
import xml.Transient;
import xml.TransientCouple;
import xml.TransientGridRef;

public class Model {

	private static final int NONE = -1;

	private class Half {
		private Component component;
		private List<TransientGridRef> transientGridRefs;
		private int lastSelectedTransientPanelIndex;

		public Half() {
			transientGridRefs = new ArrayList<TransientGridRef>();
			lastSelectedTransientPanelIndex = NONE;
		}
	}

	private Half left;
	private Half right;
	private Connections connections;
	private String activeCoupleId;

	private Coupling coupling;

	public Model() {
		left = new Half();
		right = new Half();
		connections = new Connections();
		coupling = new Coupling();
	}

	public void loadComponent(Component component, Align align) {
		// will existing component be overwritten?
		checkComponentOverwrite(align);

		// create and set up Half
		Half half = new Half();
		half.component = component;
		setHalf(align, half);
	}

	/**
	 * Gathers all data from component of each align (LEFT and RIGHT), and
	 * merges it into an empty new couple.
	 * 
	 * <p>
	 * This function will be called by GuiController. It is assumed that, at the
	 * time this function is called, both sides (align LEFT and RIGHT) have
	 * components loaded.
	 */
	public void loadCoupling() {
		// if not both components are loaded, error will be thrown
		checkBothComponentsLoaded();

		// components (incl. transients, grids)
		coupling.addComponent(left.component);
		coupling.addComponent(right.component);

		// new couple
		int component1Id = left.component.getId();
		int component2Id = right.component.getId();
		List<TransientCouple> transientCouples = 
				new ArrayList<TransientCouple>();
		Couple couple = new Couple(component1Id, component2Id, 
				transientCouples);
		coupling.addCouple(couple);
		
		// activeCoupleId
		activeCoupleId = LittleHelper.createCoupleId(component1Id, 
				component2Id);
	}

	/**
	 * Takes a Coupling object and loads it into the model.
	 * 
	 * @param coupling
	 *            coupling data from a parsed coupling xml file
	 */
	public void loadCoupling(Coupling coupling) {
		// will existing coupling or component be overwritten?
		checkOverwrite();

		// clear data
		resetData();

		// set new data
		this.coupling = coupling;
		if (!coupling.getCouples().isEmpty()) {
			String first = LittleHelper.getAlphabeticallyFirst(coupling
					.getCouples());
			Couple couple = coupling.getCouples().get(first);
			loadCouple(couple);
		} else {
			int first = LittleHelper.getKeyAtSortedPosition(
					coupling.getComponents(), 0);
			int second = LittleHelper.getKeyAtSortedPosition(
					coupling.getComponents(), 1);
			left.component = coupling.getComponents().get(first);
			right.component = coupling.getComponents().get(second);
			loadCoupling();
		}
	}

	/**
	 * Takes a Couple and updates the data with it.
	 * 
	 * @param couple
	 *            the Couple to update data
	 */
	public void loadCouple(Couple couple) {
		// left
		int id1 = couple.getComponent1Id();
		left.component = coupling.getComponents().get(id1);
		left.transientGridRefs = new ArrayList<TransientGridRef>(left.component
				.getTransientGridRefs().values());
		left.transientGridRefs = LittleHelper
				.sortByTransientRef(left.transientGridRefs);

		// right
		int id2 = couple.getComponent2Id();
		right.component = coupling.getComponents().get(id2);
		right.transientGridRefs = new ArrayList<TransientGridRef>(
				right.component.getTransientGridRefs().values());
		right.transientGridRefs = LittleHelper
				.sortByTransientRef(right.transientGridRefs);

		// connections
		for (TransientCouple transientCouple : couple.getTransientCouples()) {
			// sourceAlign
			int sourceComponentRef = transientCouple.getSourceComponentRef();
			Align sourceAlign = (sourceComponentRef == 1) ? Align.LEFT
					: Align.RIGHT;
			Half sourceHalf = getHalf(sourceAlign);
			Half targetHalf = getHalf(sourceAlign.getOther());

			// sourceIndex
			int sourceTransientGridRefId = transientCouple
					.getSourceTransientRefId();
			TransientGridRef sourceTransientGridRef = sourceHalf.component
					.getTransientGridRefs().get(sourceTransientGridRefId);
			int sourceIndex = sourceHalf.transientGridRefs
					.indexOf(sourceTransientGridRef);

			// targetIndex
			int targetTransientGridRefId = transientCouple
					.getTargetTransientRefIf();
			TransientGridRef targetTransientGridRef = targetHalf.component
					.getTransientGridRefs().get(targetTransientGridRefId);
			int targetIndex = targetHalf.transientGridRefs
					.indexOf(targetTransientGridRef);

			// create connection
			connections.addConnection(sourceAlign, sourceIndex, targetIndex);
		}
		
		// activeCoupleId
		activeCoupleId = LittleHelper.createCoupleId(id1, id2);
	}

	/**
	 * Resets all data, including coupling and connections.
	 */
	public void resetData() {
		ConsoleErrorHandler.warning("Resetting model data.");
		left = new Half();
		right = new Half();
		connections = new Connections();
		activeCoupleId = null;
		coupling = new Coupling();
	}

	public int getSize(Align align) {
		return getHalf(align).transientGridRefs.size();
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
		List<String> transientStandardNames = new ArrayList<String>();
		for (TransientGridRef transientGridRef : getHalf(align)
				.transientGridRefs) {
			Transient t = 
			transientStandardNames.add(transientGridRef.getTransientRef());
		}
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
		return getHalf(align).component.getTransientGridRefs();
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
	 * @param align
	 *            the side to check (LEFT or RIGHT)
	 */
	private void checkComponentOverwrite(Align align) {
		if (getHalf(align).component != null) {
			ConsoleErrorHandler.warning("Overriding existing Component.");
		}
	}

	/**
	 * Checks if left or right component or both exist. If yes, a warning will
	 * be printed by ConsoleErrorHandler.
	 */
	private void checkOverwrite() {
		if (left.component != null && right.component != null) {
			ConsoleErrorHandler.warning("Overriding existing Coupling.");
		} else if (left.component != null) {
			ConsoleErrorHandler.warning("Overriding left Component.");
		} else if (right.component != null) {
			ConsoleErrorHandler.warning("Overriding right Component.");
		}
	}

	/**
	 * Checks if both components (align LEFT and RIGHT) are loaded, i.e. if both
	 * Half left and Half right have a component member.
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

	/**
	 * Replaces Half left or right (according to align) with given half.
	 * 
	 * @param align
	 *            tells if left or right half will be set
	 * @param half
	 *            the half setting the values
	 */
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
				.getTransientGridRefs();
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
