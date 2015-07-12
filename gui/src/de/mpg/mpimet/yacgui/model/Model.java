package de.mpg.mpimet.yacgui.model;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;

import de.mpg.mpimet.yacgui.ui.TransientPanel.TransientPanelData;
import de.mpg.mpimet.yacgui.utils.Align;
import de.mpg.mpimet.yacgui.utils.ConsoleErrorHandler;
import de.mpg.mpimet.yacgui.utils.Helper;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;
import de.mpg.mpimet.yacgui.xml.Coupling;
import de.mpg.mpimet.yacgui.xml.Grid;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.Transient;
import de.mpg.mpimet.yacgui.xml.TransientCouple;
import de.mpg.mpimet.yacgui.xml.TransientGridRef;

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

	protected Half leftHalf;
	protected Half rightHalf;
	protected Connections connections;
	protected String activeCoupleId;

	protected Coupling coupling;
	
	private TransientCouple defaultCouplingParametersDonor;

	public Model() {
		leftHalf = new Half();
		rightHalf = new Half();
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
	 * Used for tests.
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
	 * It is assumed that, at the time this function is called, both sides 
	 * (align LEFT and RIGHT) have components loaded.
	 */
	public void createNewCouple() {
		// if not both components are loaded, error will be thrown
		checkBothComponentsLoaded();

		// new empty couple
		int component1Id = leftHalf.component.getId();
		int component2Id = rightHalf.component.getId();
		List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();
		Couple couple = new Couple(component1Id, component2Id, transientCouples);
		coupling.addCouple(couple);

		// activeCoupleId
		activeCoupleId = Helper.createCoupleId(component1Id, component2Id);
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
		leftHalf.component = coupling.getComponents().get(id1);
		loadTransientGridRefs(leftHalf, leftHalf.component);

		// right
		int id2 = couple.getComponent2Id();
		rightHalf.component = coupling.getComponents().get(id2);
		loadTransientGridRefs(rightHalf, rightHalf.component);

		// connections
		for (TransientCouple transientCouple : couple.getTransientCouples()) {
			
			// sourceAlign
			int sourceComponentRef = transientCouple.getSourceComponentRef();
			Align sourceAlign = (sourceComponentRef == 1) ? Align.LEFT : Align.RIGHT; //TODO this won't work for multiple components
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
			Couple couple = coupling.getCouples().get(first); //TODO: check while doing the multiple components task
			loadCouple(couple);
		} else {
			int first = Helper.getKeyAtSortedPosition(coupling.getComponents(), 0);
			int second = Helper.getKeyAtSortedPosition(coupling.getComponents(), 1);
			leftHalf.component = coupling.getComponents().get(first);
			rightHalf.component = coupling.getComponents().get(second);
			createNewCouple();
		}
	}

	/**
	 * Resets all data, including coupling and connections.
	 */
	public void resetData() {
		ConsoleErrorHandler.verbose("Resetting model data.");
		leftHalf = new Half();
		rightHalf = new Half();
		connections = new Connections();
		activeCoupleId = null;
		coupling = new Coupling();
	}

	public void resetData(Align align) {
		ConsoleErrorHandler.verbose("Resetting model data on the " + align + ".");
		if (align.isLeft()) {
			leftHalf = new Half();
		} else {
			rightHalf = new Half();
		}
		connections = new Connections();
		activeCoupleId = null;
		coupling = new Coupling();
	}

	public boolean isEmpty() {
		return (leftHalf.isEmpty() && rightHalf.isEmpty() && connections.isEmpty()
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
	 * Retrieves all ui data of the TransientGridRef objects
	 * that belong to given half.
	 * 
	 * @param align
	 *            which half (LEFT or RIGHT)
	 * @return list of {@link TransientPanelData}
	 */
	public List<TransientPanelData> getTransientPanelsData(Align align) {
		List<TransientPanelData> panelsDataList = new ArrayList<TransientPanelData>();
		for (TransientGridRef transientGridRef : getHalf(align).transientGridRefs) {
			
			Transient t = coupling.getTransients().get(transientGridRef.getTransientRef());
			Grid g = coupling.getGrids().get(transientGridRef.getGridRef());
			
			TransientPanelData panelData = new TransientPanelData(t.getTransientStandardName(),
					g.getAliasName(), transientGridRef.getCollectionSize());
			
			panelsDataList.add(panelData);
		}
		return panelsDataList;
	}

	/**
	 * Gets transient standard name of Transient referenced by TransientGridRef
	 * at given index at given half.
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
	 * @return all connections of active Couple
	 */
	public List<Connection> getConnections() {
		return connections.getConnections();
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
	public boolean isConnectedAt(Align align, int index) {
		return connections.hasConnectionAt(align, index);
	}

	/**
	 * Returns a connection starting or ending at given Align and index if present.
	 * 
	 * @param align
	 *            which side (LEFT or RIGHT)
	 * @param index
	 *            index of TransientGridRef
	 * @return connection at given align and index
	 */
	public Connection getConnectionAt(Align align, int index) {
		return connections.getConnectionAt(align, index);
	}

	/**
	 * Checks if a connection at given align and given index is a source.
	 * 
	 * Used for tests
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
	 * Creates and saves new Connection.
	 * 
	 * @param sourceAlign
	 *            LEFT or RIGHT
	 * @param sourceIndex
	 *            of source component panel
	 * @param targetIndex
	 *            of target component panel
	 */
	public Connection addConnection(Align sourceAlign, int sourceIndex, int targetIndex) {
		checkIndex(sourceAlign, sourceIndex);
		Connection con = null;
		try {
			con = connections.addConnection(sourceAlign, sourceIndex, targetIndex, false);
			TransientCouple transientCouple = createDefaultTransientCouple(con);
			
			Couple activeCouple = coupling.getCouples().get(activeCoupleId);
			activeCouple.getTransientCouples().add(transientCouple);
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
		
		Connection connection = getConnectionAt(align, index);
		
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		List<TransientCouple> transientCouples = activeCouple.getTransientCouples();
		int transientCoupleIndex = getTransientCoupleIndex(transientCouples, connection);
		transientCouples.remove(transientCoupleIndex);
		
		connections.removeConnection(align, index);
	}

	public TransientCouple getTransientCouple(Connection con) {
		// TODO check if activeCoupleId != null
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		List<TransientCouple> transientCouples = activeCouple.getTransientCouples();
		int index = getTransientCoupleIndex(transientCouples, con);
		return transientCouples.get(index);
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
	
	//TODO to check if is possible to optimize these methods (without getting always the index and so on)
	/**
	 * Updates the parameters of TransientCouple specified by connection to parameters of
	 * TransientCouple passed as argument.
	 * 
	 * @param connection - connection to identify the TransientCouple
	 * @param transientCoupleDonor - 
	 */
	public void updateTransientCoupleParameters(Connection connection, TransientCouple transientCoupleDonor) {
		
		Couple activeCouple = coupling.getCouples().get(activeCoupleId);
		List<TransientCouple> transientCouples = activeCouple.getTransientCouples();
		int index = getTransientCoupleIndex(transientCouples, connection);
		
		TransientCouple transientCouple = transientCouples.get(index);
		
		transientCouple.loadTransientCoupleData(transientCoupleDonor);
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
		if (leftHalf.component != null && rightHalf.component != null) {
			ConsoleErrorHandler.warning("Overriding existing Coupling.");
		} else if (leftHalf.component != null) {
			ConsoleErrorHandler.warning("Overriding left Component.");
		} else if (rightHalf.component != null) {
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
		if (leftHalf.component == null || rightHalf.component == null) {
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

	private Half getHalf(Align align) {
		if (align.isLeft()) {
			return leftHalf;
		}
		return rightHalf;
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
			leftHalf = half;
		} else {
			rightHalf = half;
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
	private void loadTransientGridRefs(Half half, Component component) {
		half.transientGridRefs = new ArrayList<TransientGridRef>(component.getTransientGridRefs().values());
		half.transientGridRefs = Helper.sortByTransientRef(half.transientGridRefs);
	}

	/**
	 * Creates TransientCouple for the given Connection. 
	 * 
	 * @param connection
	 *            representing TransientCouple
	 * @return TransientCouple with default values
	 */
	private TransientCouple createDefaultTransientCouple(Connection connection) {

		int sourceIndex = connection.getSourceIndex();
		int targetIndex = connection.getTargetIndex();
		Align sourceAlign = connection.getSourceAlign();
		Align targetAlign = connection.getTargetAlign();

		TransientGridRef sourceTgr = getHalf(sourceAlign).transientGridRefs.get(sourceIndex);
		TransientGridRef targetTgr = getHalf(targetAlign).transientGridRefs.get(targetIndex);
		int transientId = sourceTgr.getTransientRef();
		
		int sourceComponentRef = getHalf(sourceAlign).component.getId();
		
		int sourceTransientGridRefId = sourceTgr.getId();
		int targetTransienGridtRefId = targetTgr.getId();
		TransientCouple defaultTransientCouple = new TransientCouple(transientId, sourceComponentRef, 
				sourceTransientGridRefId, targetTransienGridtRefId);
		
		if (defaultCouplingParametersDonor != null) {
			defaultTransientCouple.loadTransientCoupleData(defaultCouplingParametersDonor);
		}
		return defaultTransientCouple;
	}

	public void setDefaultCouplingParameter(TransientCouple donor) {
		if (donor == null) {
			defaultCouplingParametersDonor = null;
		} else {
			defaultCouplingParametersDonor = new TransientCouple(0, 0, 0, 0);
			defaultCouplingParametersDonor.loadTransientCoupleData(donor);
		}
	}
	
	public TransientCouple getDefaultCouplingParameter() {
		return defaultCouplingParametersDonor;
	}
}
