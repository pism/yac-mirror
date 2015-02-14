package de.mpg.mpimet.yacgui.model;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;

import de.mpg.mpimet.yacgui.utils.Align;
import de.mpg.mpimet.yacgui.utils.ConsoleErrorHandler;
import de.mpg.mpimet.yacgui.utils.Helper;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;
import de.mpg.mpimet.yacgui.xml.Coupling;
import de.mpg.mpimet.yacgui.xml.DebugMode;
import de.mpg.mpimet.yacgui.xml.Grid;
import de.mpg.mpimet.yacgui.xml.Timestep;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.Transient;
import de.mpg.mpimet.yacgui.xml.TransientCouple;
import de.mpg.mpimet.yacgui.xml.TransientGridRef;
import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;

public class Model {

	protected static final int NONE = -1;

	protected class Half {
		public Component component;
		public List<TransientGridRef> transientGridRefs;
		public int lastSelectedTransientPanelIndex;

		public Half() {
			transientGridRefs = new ArrayList<TransientGridRef>();
			lastSelectedTransientPanelIndex = NONE;
		}

		public boolean isEmpty() {
			return (component == null && transientGridRefs.isEmpty() && lastSelectedTransientPanelIndex == NONE);
		}
	}

	protected Half left;
	protected Half right;
	protected Connections connections;
	protected String activeCoupleId;

	protected Coupling coupling;

	protected Timestep defaultTimestep = Timestep.getDefault();
	
	protected boolean defaultUseSourceMask = true;
	protected boolean defaultUseTargetMask = true;
	protected List<Interpolation> defaultInterpolations = new ArrayList<Interpolation>();
	
	protected Double defaultMaskValue = null;
	protected DebugMode defaultDebugMode = DebugMode.getDefault();
	protected boolean defaultEnforceWriteRestart = false;

	public Model() {
		left = new Half();
		right = new Half();
		connections = new Connections();
		coupling = new Coupling();
	}

	/**
	 * Loads given Component at given align.
	 * 
	 * @param component
	 *            component to be loaded
	 * @param align
	 *            which side (LEFT or RIGHT)
	 */
	public void loadComponent(Component component, Align align) {
		// will existing component be overwritten?
		if (checkComponentOverwrite(align)) {
			resetData(align);
		}

		Component updatedComponent = coupling.addComponent(component);

		// create and set up Half
		Half half = new Half();
		half.component = updatedComponent;
		loadTransientGridRefs(half, updatedComponent);
		setHalf(align, half);
	}

	/**
	 * Loads given Component into the model without assigning it to one side of
	 * the GUI.
	 * 
	 * @param component
	 *            component to be loaded
	 */
	public void loadComponent(Component component) {
		coupling.addComponent(component);
	}

	/**
	 * Creates an empty {@link Couple}.
	 * 
	 * <p>
	 * Gathers all data from component of each align (LEFT and RIGHT), and
	 * merges it into an empty new couple.
	 * 
	 * <p>
	 * This function will be called by GuiController. It is assumed that, at the
	 * time this function is called, both sides (align LEFT and RIGHT) have
	 * components loaded.
	 */
	public void loadNewCouple() {
		// if not both components are loaded, error will be thrown
		checkBothComponentsLoaded();

		// new empty couple
		int component1Id = left.component.getId();
		int component2Id = right.component.getId();
		List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();
		Couple couple = new Couple(component1Id, component2Id, transientCouples);
		coupling.addCouple(couple);

		// activeCoupleId
		activeCoupleId = Helper.createCoupleId(component1Id, component2Id);
	}

	/**
	 * Updates current {@link Couple} with connection information.
	 * 
	 * <p>
	 * Gathers data from {@link #connections}, transforms them and saves it in
	 * {@link #coupling}.
	 * 
	 * <p>
	 * This function will be called by GuiController. It is assumed that, at the
	 * time this function is called, both sides (align LEFT and RIGHT) have
	 * components loaded.
	 */
	public void loadCouple() {
		// if not both components are loaded, error will be thrown
		checkBothComponentsLoaded();
		// if list of couples is empty, load a new couple
		if (!isCoupleLoaded()) {
			loadNewCouple();
		}
		List<TransientCouple> transientCouples = createTransientCouplesFromConnections();
		updateCouple(transientCouples);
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
		loadTransientGridRefs(left, left.component);

		// right
		int id2 = couple.getComponent2Id();
		right.component = coupling.getComponents().get(id2);
		loadTransientGridRefs(right, right.component);

		// connections
		for (TransientCouple transientCouple : couple.getTransientCouples()) {
			
			// sourceAlign
			int sourceComponentRef = transientCouple.getSourceComponentRef();
			Align sourceAlign = (sourceComponentRef == 1) ? Align.LEFT : Align.RIGHT;
			Half sourceHalf = getHalf(sourceAlign);
			Half targetHalf = getHalf(sourceAlign.getOther());

			// sourceIndex
			int sourceTransientGridRefId = transientCouple.getSourceTransientGridRefId();
			TransientGridRef sourceTransientGridRef = sourceHalf.component
					.getTransientGridRefs().get(sourceTransientGridRefId);
			int sourceIndex = sourceHalf.transientGridRefs.indexOf(sourceTransientGridRef);

			// targetIndex
			int targetTransientGridRefId = transientCouple.getTargetTransientGridRefIf();
			TransientGridRef targetTransientGridRef = targetHalf.component
					.getTransientGridRefs().get(targetTransientGridRefId);
			int targetIndex = targetHalf.transientGridRefs.indexOf(targetTransientGridRef);

			// create connection
			try {
				connections.addConnection(sourceAlign, sourceIndex, targetIndex, !transientCouple.getInterpolations().isEmpty());
			} catch (IllegalConnectionException e) {
				ConsoleErrorHandler.error(e);
			}
		}

		// activeCoupleId
		activeCoupleId = Helper.createCoupleId(id1, id2);
	}

	/**
	 * Takes a Coupling object and loads it into the model.
	 * 
	 * @param coupling
	 *            coupling data from a parsed coupling xml file
	 */
	public void loadCoupling(Coupling coupling) {
		// check if coupling is complete
		checkCoupling(coupling);
		// will existing coupling or component be overwritten?
		checkOverwrite();

		// clear data
		resetData();

		// set new data
		this.coupling = coupling;
		
		if (!coupling.getCouples().isEmpty()) {
			String first = Helper.getAlphabeticallyFirst(coupling.getCouples());
			Couple couple = coupling.getCouples().get(first);
			loadCouple(couple);
		} else {
			int first = Helper.getKeyAtSortedPosition(coupling.getComponents(), 0);
			int second = Helper.getKeyAtSortedPosition(coupling.getComponents(), 1);
			left.component = coupling.getComponents().get(first);
			right.component = coupling.getComponents().get(second);
			loadNewCouple();
		}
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

	public void resetData(Align align) {
		ConsoleErrorHandler.warning("Resetting model data on the " + align + ".");
		if (align.isLeft()) {
			left = new Half();
		} else {
			right = new Half();
		}
		connections = new Connections();
		activeCoupleId = null;
		coupling = new Coupling();
	}

	public boolean isEmpty() {
		return (left.isEmpty() && right.isEmpty() && connections.isEmpty()
				&& activeCoupleId == null && coupling.isEmpty());
	}

	public boolean isEmpty(Align align) {
		return (getHalf(align).isEmpty());
	}

	public Coupling getCoupling() {
		return coupling;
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

	/**
	 * Retrieves all standard transient names of the TransientGridRef objects
	 * that belong to given half.
	 * 
	 * <p>
	 * TODO: Optimization: create member List<String> transientStandardNames to
	 * half and assign values if this method is executed the first time (lazy
	 * initialization).
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @return transient standard names of given half
	 */
	public List<String> getTransientStandardNames(Align align) {
		List<String> transientStandardNames = new ArrayList<String>();
		for (TransientGridRef transientGridRef : getHalf(align).transientGridRefs) {
			int transientId = transientGridRef.getTransientRef();
			Transient t = coupling.getTransients().get(transientId);
			transientStandardNames.add(t.getTransientStandardName());
		}
		return transientStandardNames;
	}

	/**
	 * Retrieves all grid names of the TransientGridRef objects that belong to
	 * given half.
	 * 
	 * <p>
	 * TODO: Optimization: create member List<String> gridNames to half and
	 * assign values if this method is executed the first time (lazy
	 * initialization).
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @return grid names of given half
	 */
	public List<String> getGridNames(Align align) {
		List<String> gridNames = new ArrayList<String>();
		for (TransientGridRef transientGridRef : getHalf(align).transientGridRefs) {
			int gridId = transientGridRef.getGridRef();
			Grid g = coupling.getGrids().get(gridId);
			gridNames.add(g.getAliasName());
		}
		return gridNames;
	}
	
	public List<Integer> getCollectionSizeArray(Align align) {
		List<Integer> colSizeArray = new ArrayList<Integer>();
		for (TransientGridRef gridRef : getHalf(align).transientGridRefs) {
			int collectionSize = gridRef.getCollectionSize();
			colSizeArray.add(collectionSize);
		}
		return colSizeArray;
	}

	/**
	 * Checks if the Transient at index is referenced more than once in the
	 * TransientGridRefs of given half.
	 * 
	 * @param align
	 *            at which side (LEFT or RIGHT)
	 * @param index
	 *            referencing TransientGridRef
	 * @return true if Transient is referenced more than once
	 */
	public boolean hasSeveral(Align align, int index) {
		checkIndex(align, index);
		List<TransientGridRef> transientGridRefs = getHalf(align).transientGridRefs;
		int transientId = transientGridRefs.get(index).getTransientRef();
		int number = 0;
		for (TransientGridRef transientGridRef : transientGridRefs) {
			if (transientGridRef.getTransientRef() == transientId) {
				++number;
			}
		}
		return (number > 1);
	}

	/**
	 * Gets transient standard name of Transient referenced by TransientGridRef
	 * at given index at given half.
	 * 
	 * <p>
	 * TODO: Optimization: use List<String> transientStandardNames as new member
	 * of half.
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @param index
	 *            position in TransientGridRefs
	 * @return transient standard name
	 */
	public String getTransientStandardName(Align align, int index) {
		checkIndex(align, index);
		int transientId = getHalf(align).transientGridRefs.get(index).getTransientRef();
		return coupling.getTransients().get(transientId).getTransientStandardName();
	}

	/**
	 * Gets alias name of Grid referenced by TransientGridRef at given index at
	 * given half.
	 * 
	 * <p>
	 * TODO: Optimization: use List<String> gridNames as new member of half.
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @param index
	 *            position in TransientGridRefs
	 * @return alias name of Grid
	 */
	public String getGridName(Align align, int index) {
		checkIndex(align, index);
		int gridId = getHalf(align).transientGridRefs.get(index).getGridRef();
		return coupling.getGrids().get(gridId).getAliasName();
	}
	
	/**
	 * Gets collection size parameter of TransientGridRef
	 * at given index at given half.
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @param index
	 *            position in TransientGridRefs
	 * @return collection size
	 */
	public int getCollectionSize(Align align, int index) {
		checkIndex(align, index);
		int collectionSize = getHalf(align).transientGridRefs.get(index).getCollectionSize();
		return collectionSize;
	}
	
	/**
	 * Gets list of TransientGridRefs of given half. The list is sorted by
	 * transient standard names of references Transients.
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @return sorted list of TransientGridRefs
	 */
	public List<TransientGridRef> getTransientGridRefs(Align align) {
		return getHalf(align).transientGridRefs;
	}

	/**
	 * Gets map of TransientGridRef as in Component of given half.
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @return TransientGridRefs as map of (transientGridRef-ID :
	 *         TransientGridRef)
	 */
	public Map<Integer, TransientGridRef> getComponentTransientGridRefs(Align align) {
		return getHalf(align).component.getTransientGridRefs();
	}

	/**
	 * @return transients as map of (transientID : Transient)
	 */
	public Map<Integer, Transient> getTransients() {
		return coupling.getTransients();
	}

	/**
	 * @return grids as map of (gridId : Grid)
	 */
	public Map<Integer, Grid> getGrids() {
		return coupling.getGrids();
	}
	
	public TimestepUnit getTimestepUnit() {
		return coupling.getTimestepUnit();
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

	/**
	 * Checks if there is an incoming or outgoing connection at given align at
	 * given index.
	 * 
	 * @param align
	 *            which side (LEFT or RIGHT)
	 * @param index
	 *            index of TransientGridRef
	 * @return true if connection exists
	 */
	public boolean isConnected(Align align, int index) {
		return connections.hasConnectionAt(align, index);
	}

	/**
	 * Checks if a connection at given align and given index is a source.
	 * 
	 * @param align
	 *            which side (LEFT or RIGHT)
	 * @param index
	 *            index of TransientGridRef
	 * @return true if connection is source
	 */
	public boolean isSource(Align align, int index) {
		return connections.hasSourceAt(align, index);
	}

	/**
	 * @return all connections of active Couple
	 */
	public List<Connection> getConnections() {
		return connections.getConnections();
	}

	/**
	 * Returns a list of all Connections starting or ending at given Align and
	 * index.
	 * 
	 * @param align
	 *            which side (LEFT or RIGHT)
	 * @param index
	 *            index of TransientGridRef
	 * @return connection at given align and index
	 */
	public List<Connection> getConnectionsAt(Align align, int index) {
		return connections.getConnectionsAt(align, index);
	}

	/**
	 * Creates and saves new Connection.
	 * 
	 * @param sourceAlign
	 *            LEFT or RIGHT
	 * @param sourceIndex
	 *            of source component panel
	 * @param targetIndex
	 *            of target component panel
	 */
	public Connection setConnection(Align sourceAlign, int sourceIndex, int targetIndex) {
		checkIndex(sourceAlign, sourceIndex);
		Connection con = null;
		try {
			con = connections.addConnection(sourceAlign, sourceIndex, targetIndex, false);
			List<TransientCouple> updatedTransientCouples = createTransientCouplesFromConnections();
			updateCouple(updatedTransientCouples);
		} catch (IllegalConnectionException e) {
			ConsoleErrorHandler.error(e);
		}
		return con;
	}

	/**
	 * Removes Connection at given align and given index.
	 * 
	 * @param align
	 *            side where to remove (LEFT or RIGHT)
	 * @param index
	 *            index where to remove
	 */
	public void removeConnection(Align align, int index) {
		connections.removeConnection(align, index);
		List<TransientCouple> updatedTransientCouples = createTransientCouplesFromConnections();
		updateCouple(updatedTransientCouples);
	}

	public void setCouplingData(Connection connection, boolean useSourceMask, boolean useTargetMask, 
			List<Interpolation> interpolations) {
		updateTransientCouple(connection, useSourceMask, useTargetMask, interpolations);
	}
	
	public void setCouplingData(Connection connection, Timestep timestep) {
		updateTransientCouple(connection, timestep);
	}
	
	public void setCouplingData(Connection connection, Double maskValue,
			DebugMode debugMode, boolean enforceWriteRestart) {
		updateTransientCouple(connection, maskValue, debugMode, enforceWriteRestart);
	}
	
	public class DataCollection {
		public boolean useSourceMask;
		public boolean useTargetMask;
		public List<Interpolation> interpolations;
		
		public Timestep timestep;
		
		public DebugMode debugMode;
		public boolean enforceWriteRestart;
		public Double maskValue;
	}
	
	public DataCollection getCouplingData(Connection connection) {
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		List<TransientCouple> transientCouples = activeCouple.getTransientCouples();
		int index = getTransientCoupleIndex(transientCouples, connection);
		TransientCouple transientCouple = transientCouples.get(index);
		
		DataCollection collection = new DataCollection();
		collection.useSourceMask = transientCouple.getUseSourceMask();
		collection.useTargetMask = transientCouple.getUseTargetMask();
		collection.interpolations = transientCouple.getInterpolations();
		collection.timestep = transientCouple.getTimestep();
		collection.maskValue = transientCouple.getMaskValue();
		collection.debugMode = transientCouple.getDebugMode();
		collection.enforceWriteRestart = transientCouple.isEnforceWriteRestart();
		return collection;
	}

	/**
	 * Checks if component exists at given Align. If yes, a warning will be
	 * printed by ConsoleErrorHandler.
	 * 
	 * @param align
	 *            the side to check (LEFT or RIGHT)
	 */
	private boolean checkComponentOverwrite(Align align) {
		if (getHalf(align).component != null) {
			ConsoleErrorHandler.warning("Overriding existing Component.");
			return true;
		}
		return false;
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

	/**
	 * Checks if given Coupling has at least 2 Components.
	 * 
	 * @param coupling
	 *            Coupling to be checked
	 * @throws Error
	 */
	private static void checkCoupling(Coupling coupling) {
		if (coupling.getComponents().size() < 2) {
			throw new Error("Coupling is incomplete");
		}
	}

	/**
	 * Checks if given index is in range of the array of TransientGridRefs of
	 * the component at given align.
	 * 
	 * @param align
	 *            LEFT or RIGHT
	 * @param index
	 *            of transient panel
	 */
	private void checkIndex(Align align, int index) {
		int size = getHalf(align).transientGridRefs.size();
		if (index >= size) {
			String message = "transientGridRefs of " + align + " only has " + size + " elements";
			ConsoleErrorHandler.error(message);
			throw new IndexOutOfBoundsException(message);
		}
	}

	/**
	 * Checks if there is at least one Couple loaded in {@link #coupling}.
	 * 
	 * @return true if list of couples is not empty
	 */
	private boolean isCoupleLoaded() {
		return !coupling.getCouples().isEmpty();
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

	/**
	 * Loads TransientGridRefs from given Component into given half. Takes care
	 * of sorting the list by transientRef.
	 * 
	 * @param half
	 *            where to save the transientGridRefs
	 * @param component
	 *            where to take transientGridRefs from
	 */
	private static void loadTransientGridRefs(Half half, Component component) {
		half.transientGridRefs = new ArrayList<TransientGridRef>(component.getTransientGridRefs().values());
		half.transientGridRefs = Helper.sortByTransientRef(half.transientGridRefs);
	}

	/**
	 * Updates the TransientCouples of active Couple.
	 * 
	 * @param transientCouples
	 *            the transientCouples to set
	 */
	private void updateCouple(List<TransientCouple> transientCouples) {
		// TODO check if activeCoupleId != null
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		activeCouple.setTransientCouples(transientCouples);
		coupling.getCouples().put(activeCoupleId, activeCouple);
	}
			//TODO: awful copy-past, good refactoring is needed
	private void updateTransientCouple(Connection connection, boolean useSourceMask,
			Boolean useTargetMask, List<Interpolation> interpolations) {
		
		// TODO check if activeCoupleId != null
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		List<TransientCouple> transientCouples = activeCouple.getTransientCouples();
		int index = getTransientCoupleIndex(transientCouples, connection);
		TransientCouple couple = transientCouples.get(index); 
		couple.setInterpolations(interpolations);
		couple.setUseSourceMask(useSourceMask);
		couple.setUseTargetMask(useTargetMask);
//		coupling.getCouples().put(activeCoupleId, activeCouple);
	}
	
	private void updateTransientCouple(Connection connection, Timestep timestep) {
		// TODO check if activeCoupleId != null
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		List<TransientCouple> transientCouples = activeCouple.getTransientCouples();
		int index = getTransientCoupleIndex(transientCouples, connection);
		transientCouples.get(index).setTimestep(timestep);
//		coupling.getCouples().put(activeCoupleId, activeCouple);
	}
	
	private void updateTransientCouple(Connection connection, Double maskValue,
			DebugMode debugMode, boolean enforceWriteRestart) {
		// TODO check if activeCoupleId != null
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		List<TransientCouple> transientCouples = activeCouple.getTransientCouples();
		int index = getTransientCoupleIndex(transientCouples, connection);
		transientCouples.get(index).setMaskValue(maskValue);
		transientCouples.get(index).setDebugMode(debugMode);
		transientCouples.get(index).setEnforceWriteRestart(enforceWriteRestart);
	}

	/**
	 * Takes given Connections and transforms its data into a list of
	 * TransientCouples.
	 * 
	 * @param connections
	 *            Connections to transform into TransientCouples
	 * @return list of TransientCouple
	 */
	private List<TransientCouple> createTransientCouplesFromConnections() {
		List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();
		for (Connection connection : connections.getConnections()) {
			transientCouples.addAll(createTransientCouple(connection));
		}
		return transientCouples;
	}

	/**
	 * Creates TransientCouples for the given Connection. As values, the default
	 * values will be used:<br>
	 * {@link Model#defaultTimestep}<br>
	 * {@link Model#defaultInterpolationDoneBy}<br>
	 * {@link Model#defaultInterpolations}<br>
	 * {@link Model#defaultMaskValue}<br>
	 * {@link Model#defaultDebugMode}<br>
	 * {@link Model#defaultEnforceWriteRestart}<br>
	 * 
	 * @param connection
	 *            representing TransientCouple
	 * @return List of TransientCouple with default values
	 */
	private List<TransientCouple> createTransientCouple(Connection connection) {

		int sourceIndex = connection.getSourceIndex();
		int targetIndex = connection.getTargetIndex();
		Align sourceAlign = connection.getSourceAlign();
		Align targetAlign = connection.getTargetAlign();

		List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();

		TransientGridRef sourceTgr = getHalf(sourceAlign).transientGridRefs.get(sourceIndex);
		TransientGridRef targetTgr = getHalf(targetAlign).transientGridRefs.get(targetIndex);
		int transientId = sourceTgr.getTransientRef();
		// TODO check if sourceTgr.getTransientRef() ==
		// targetTgr.getTransientRef()
		int sourceComponentRef = (sourceAlign == Align.LEFT ? 1 : 2);
		int sourceTransientGridRefId = sourceTgr.getId();
		int targetTransienGridtRefId = targetTgr.getId();
		TransientCouple transientCouple = new TransientCouple(transientId, sourceComponentRef,
				sourceTransientGridRefId, targetTransienGridtRefId, defaultTimestep,
				defaultUseSourceMask, defaultUseTargetMask,
				defaultInterpolations, defaultMaskValue, defaultDebugMode,
				defaultEnforceWriteRestart);
		transientCouples.add(transientCouple);

		return transientCouples;
	}

	/**
	 * Determines which of the {@link TransientCouple} elements in
	 * transientCouples corresponds to given {@link Connection}.
	 * 
	 * <p>
	 * Returns -1 if a corresponding TransientCouple could not be found.
	 * 
	 * @param transientCouples
	 *            list to search in
	 * @param connection
	 *            to search for
	 * @return index of corresponding TransientCouple element in the list
	 */
	private int getTransientCoupleIndex(List<TransientCouple> transientCouples, Connection connection) {

		int sourceIndex = connection.getSourceIndex();
		int targetIndex = connection.getTargetIndex();
		Align sourceAlign = connection.getSourceAlign();
		Align targetAlign = connection.getTargetAlign();

		for (TransientCouple transientCouple : transientCouples) {
			TransientGridRef sourceTgr = getHalf(sourceAlign).transientGridRefs.get(sourceIndex);
			TransientGridRef targetTgr = getHalf(targetAlign).transientGridRefs.get(targetIndex);
			if (transientCouple.getSourceTransientGridRefId() == sourceTgr.getId()
					&& transientCouple.getTargetTransientGridRefIf() == targetTgr.getId()) {
				return transientCouples.indexOf(transientCouple);
			}
		}

		return -1;
	}
}
