package de.mpg.mpimet.yacgui.model;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Set;

import de.mpg.mpimet.yacgui.ui.TransientPanel.TransientPanelData;
import de.mpg.mpimet.yacgui.utils.Logger;
import de.mpg.mpimet.yacgui.utils.Utils;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;
import de.mpg.mpimet.yacgui.xml.Coupling;
import de.mpg.mpimet.yacgui.xml.Grid;
import de.mpg.mpimet.yacgui.xml.Timestep;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.Transient;
import de.mpg.mpimet.yacgui.xml.TransientCouple;
import de.mpg.mpimet.yacgui.xml.TransientGridRef;

/**
 * Copyright (c) 2013 Max-Planck-Institute for Meteorology, Hamburg.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 *   - Neither the name of Oracle or the names of its
 *     contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * Class containing the data model of coupling
 * 
 * @author Maxim Yastremsky
 */
public class Model {

	protected static final int NONE = -1;
	
	/**
	 * Enumeration to specify a position of a component in GUI (left or right side).
	 */
	public enum Align {
		LEFT,
		RIGHT;
		
		public Align getOpposite() {
			switch (this) {
			case LEFT: return RIGHT;
			case RIGHT: return LEFT;
			default: return null;
			}
		}
		
		public boolean isLeft() {
			return this.equals(LEFT);
		}
		
		public boolean isRight() {
			return this.equals(RIGHT);
		}
	}

	/** Helper class to hold the data of component loaded in left or right part of GUI
	 */
	protected class Side {
		
		public Component component;
		public List<TransientGridRef> sortedTransientGridRefs;
		
		public int lastSelectedTransientPanelIndex;

		public Side() {
			sortedTransientGridRefs = new ArrayList<TransientGridRef>();
			lastSelectedTransientPanelIndex = NONE;
		}
		
		public Side(Component component) {
			this.component = component;
			lastSelectedTransientPanelIndex = NONE;
			loadTransientGridRefs();
		}
		
		/**
		 * Loads TransientGridRefs from component. Takes care of sorting the list by transientRef.
		 */
		private void loadTransientGridRefs() {
			List<TransientGridRef> componentTransientGridRefs = 
					new ArrayList<TransientGridRef>(component.getTransientGridRefs().values()); 
			sortedTransientGridRefs = Utils.sortByTransientGridRefId(componentTransientGridRefs);
		}
		
		private int getIndexInSortedTransientGridRefsArray(int transientGridRefId) {
			TransientGridRef sourceTransientGridRef = component.getTransientGridRefs().get(transientGridRefId);
			return sortedTransientGridRefs.indexOf(sourceTransientGridRef);
		}

		public boolean isEmpty() {
			return (component == null && sortedTransientGridRefs.isEmpty());
		}
	}

	protected Side leftSide;
	protected Side rightSide;
	
	protected Connections connections;
	protected String activeCoupleId;

	protected Coupling coupling;
	
	private TransientCouple defaultCouplingParametersDonor;

	public Model() {
		resetData();
	}
	
	/**
	 * Loads given Component at given align, or removes it if component is null
	 * 
	 * @param component
	 *            component to be loaded, or null to remove the component at give align
	 * @param align
	 *            which side (LEFT or RIGHT), or null if we load the next after two components
	 */
	public void addComponent(Component component, Align align) {
		if (align != null && checkComponentOverwrite(align)) {
			coupling.removeComponent(getSide(align).component);
		}
		
		if (component != null) {
			Component updatedComponent = coupling.addComponent(component);
			
			if (align != null) {	
				// create and set up Half
				Side side = new Side(updatedComponent);
				setSide(align, side);
				
				if (activeCoupleId != null) {
					activeCoupleId = null;
				}
			}
		} else { //component is null: the user deletes the component using component panel's close button
			if (align != null) {
				setSide(align, new Side());
			}
		}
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
		int component1Id = leftSide.component.getId();
		int component2Id = rightSide.component.getId();
		List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();
		Couple couple = new Couple(component1Id, component2Id, transientCouples);
		
		activeCoupleId = coupling.addCouple(couple);
	}
	
	/**
	 * Loads two components into the model to show them in UI.
	 * 
	 * @param leftCompId
	 * @param rightCompId
	 */
	public void loadComponents(int leftCompId, int rightCompId) {
		
		if (!leftSide.isEmpty() && leftSide.component.getId() == leftCompId 
				&& !rightSide.isEmpty() && rightSide.component.getId() == rightCompId) {
			return;
		}
		
		leftSide = new Side(coupling.getComponentsMap().get(leftCompId));
		rightSide = new Side(coupling.getComponentsMap().get(rightCompId));
		
		connections.getConnections().clear();
		
		String coupleId = Utils.getCoupleId(leftCompId, rightCompId);
		
		Couple couple = coupling.getCouples().get(coupleId);
		
		if (couple == null) {
			activeCoupleId = null;
		} else {
			// creating connections from transientCouplesList
			for (TransientCouple transientCouple : couple.getTransientCouples()) {
				
				// sourceAlign
				int sourceComponentRef = transientCouple.getSourceComponentRef();
				int sourceComponentId = couple.getComponentIdForComponentRef(sourceComponentRef);
				
				Align sourceAlign = leftSide.component.getId() == sourceComponentId ? Align.LEFT : Align.RIGHT;
				Side sourceSide = getSide(sourceAlign);
				Side targetSide = getSide(sourceAlign.getOpposite());
				
				int sourceTransientGridRefId = transientCouple.getSourceTransientGridRefId();
				int sourceIndex = sourceSide.getIndexInSortedTransientGridRefsArray(sourceTransientGridRefId);
				
				// targetIndex
				int targetTransientGridRefId = transientCouple.getTargetTransientGridRefIf();
				int targetIndex = targetSide.getIndexInSortedTransientGridRefsArray(targetTransientGridRefId);
				
				// create connection
				try {
					connections.addConnection(sourceAlign, sourceIndex, targetIndex, transientCouple.getInterpolations() != null 
							&& !transientCouple.getInterpolations().isEmpty());
				} catch (IllegalConnectionException e) {
					Logger.logError("IllegalConnectionException during adding new connection", e);
				}
			}
			
			activeCoupleId = coupleId;
		}
	}

	/**
	 * Takes a Coupling object and loads it into the model.
	 * 
	 * @param coupling
	 *            coupling data from a parsed coupling xml file
	 */
	public void loadCoupling(Coupling coupling) {
		// check if coupling is complete
		checkValidComponentsSize(coupling);
		
		// clear data
		resetData();

		// set new data
		this.coupling = coupling;
		
		int leftCompId = 0;
		int rightCompId = 0;
		
		if (!coupling.getCouples().isEmpty()) {
			String firstCoupleKey = Utils.getAlphabeticallyFirst(coupling.getCouples());
			Couple couple = coupling.getCouples().get(firstCoupleKey);
			leftCompId = couple.getComponent1Id();
			rightCompId = couple.getComponent2Id();
		} else {
			leftCompId = Utils.getKeyAtSortedPosition(coupling.getComponentsMap(), 0);
			rightCompId = Utils.getKeyAtSortedPosition(coupling.getComponentsMap(), 1);
		}

		loadComponents(leftCompId, rightCompId);
	}

	/**
	 * Resets all data, including coupling and connections.
	 */
	public void resetData() {
		leftSide = new Side();
		rightSide = new Side();
		connections = new Connections();
		coupling = new Coupling();
		activeCoupleId = null;
	}

	public boolean isEmpty() {
		return (leftSide.isEmpty() && rightSide.isEmpty() && connections.isEmpty()
				&& activeCoupleId == null && coupling.isEmpty());
	}

	public boolean isEmpty(Align align) {
		return (getSide(align).isEmpty());
	}

	public Coupling getCoupling() {
		return coupling;
	}

	public int getSize(Align align) {
		return getSide(align).sortedTransientGridRefs.size();
	}

	public int getComponentId(Align align) {
		if (getSide(align).component != null) {
			return getSide(align).component.getId();
		}
		return 0;
	}

	public String getComponentName(Align align) {
		if (getSide(align).component != null) {
			return getSide(align).component.getName();
		}
		return null;
	}

	public String getComponentModel(Align align) {
		if (getSide(align).component != null) {
			return getSide(align).component.getModel();
		}
		return null;
	}

	public String getComponentSimulated(Align align) {
		if (getSide(align).component != null) {
			return getSide(align).component.getSimulated();
		}
		return null;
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
		for (TransientGridRef transientGridRef : getSide(align).sortedTransientGridRefs) {
			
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
		int transientId = getSide(align).sortedTransientGridRefs.get(index).getTransientRef();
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
		int gridId = getSide(align).sortedTransientGridRefs.get(index).getGridRef();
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
		int collectionSize = getSide(align).sortedTransientGridRefs.get(index).getCollectionSize();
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
		return getSide(align).sortedTransientGridRefs;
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
		return (getSide(align).lastSelectedTransientPanelIndex > NONE);
	}

	public int getLastSelectedTransientPanelIndex(Align align) {
		return getSide(align).lastSelectedTransientPanelIndex;
	}

	public void setLastSelectedTransientPanelIndex(Align align, int index) {
		getSide(align).lastSelectedTransientPanelIndex = index;
	}

	public void resetLastSelectedTransientPanelIndex(Align align) {
		getSide(align).lastSelectedTransientPanelIndex = NONE;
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
	 * @return connection
	 */
	public Connection addConnection(Align sourceAlign, int sourceIndex, int targetIndex) {
		checkIndex(sourceAlign, sourceIndex);
		
		if (activeCoupleId == null || activeCoupleId.equals("")) {
			createNewCouple();
		}
		
		Connection con = null;
		try {
			con = connections.addConnection(sourceAlign, sourceIndex, targetIndex, false);
			Couple activeCouple = coupling.getCouples().get(activeCoupleId);

			TransientCouple transientCouple = createDefaultTransientCouple(con, activeCouple);
			
			//in case of user specified default coupling info has already interpolations
			con.setHavingInterpolations(transientCouple.getInterpolations() != null && !transientCouple.getInterpolations().isEmpty());
			
			activeCouple.getTransientCouples().add(transientCouple);
		} catch (IllegalConnectionException e) {
			Logger.logError(e.getMessage());;
		}
		return con;
	}
	
	/**
	 * Checks alignment of component
	 * 
	 * @param align
	 * @return true, if component specified with align is coupled with any other component
	 */
	public boolean isComponentCoupled(Align align) {
		String componentId = String.valueOf(getSide(align).component.getId());
		Set<String> keys = coupling.getCouples().keySet();
		
		for (String key : keys) {
			if (key.contains(componentId)) {
				return true;
			}
		}
		return false;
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
		
		if (transientCouples.isEmpty()) {
			coupling.getCouples().remove(activeCoupleId);
			activeCoupleId = null;
		}
	}

	public TransientCouple getTransientCouple(Connection con) {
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
	//TODO to check if is possible to optimize these methods (without getting always the index)
	private int getTransientCoupleIndex(List<TransientCouple> transientCouples, Connection connection) {
		
		int sourceIndex = connection.getSourceIndex();
		int targetIndex = connection.getTargetIndex();
		Align sourceAlign = connection.getSourceAlign();
		Align targetAlign = connection.getTargetAlign();

		for (TransientCouple transientCouple : transientCouples) {
			TransientGridRef sourceTgr = getSide(sourceAlign).sortedTransientGridRefs.get(sourceIndex);
			TransientGridRef targetTgr = getSide(targetAlign).sortedTransientGridRefs.get(targetIndex);
			
			if (transientCouple.getSourceTransientGridRefId() == sourceTgr.getId()
					&& transientCouple.getTargetTransientGridRefIf() == targetTgr.getId()) {
				return transientCouples.indexOf(transientCouple);
			}
		}
		return -1;
	}
	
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
	 * @return status
	 */
	private boolean checkComponentOverwrite(Align align) {
		if (getSide(align).component != null) {
			return true;
		}
		return false;
	}

	/**
	 * Checks if both components (align LEFT and RIGHT) are loaded, i.e. if both
	 * Half left and Half right have a component member.
	 * 
	 * @throws IllegalStateException Error
	 */
	private void checkBothComponentsLoaded() {
		if (leftSide.component == null || rightSide.component == null) {
			throw new IllegalStateException("Not both components are loaded");
		}
	}

	/**
	 * Checks if given Coupling has at least 2 Components.
	 * 
	 * @param coupling
	 *            Coupling to be checked
	 */
	private void checkValidComponentsSize(Coupling coupling) {
		if (coupling.getComponentsMap().size() < 2) {
			throw new IllegalStateException("Coupling is incomplete");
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
		int size = getSide(align).sortedTransientGridRefs.size();
		if (index >= size) {
			String message = "transientGridRefs of " + align + " only has " + size + " elements";
			throw new IndexOutOfBoundsException(message);
		}
	}

	private Side getSide(Align align) {
		if (align.isLeft()) {
			return leftSide;
		}
		return rightSide;
	}

	/**
	 * Replaces side with given side.
	 * 
	 * @param align
	 *            tells if left or right half will be set
	 * @param side
	 *            the side setting the values
	 */
	private void setSide(Align align, Side side) {
		if (align.isLeft()) {
			leftSide = side;
		} else {
			rightSide = side;
		}
	}

	/**
	 * Creates TransientCouple for the given Connection. 
	 * 
	 * @param connection
	 *            representing TransientCouple
	 * @param activeCouple 
	 * @return TransientCouple with default values
	 */
	private TransientCouple createDefaultTransientCouple(Connection connection, Couple activeCouple) {

		int sourceIndex = connection.getSourceIndex();
		int targetIndex = connection.getTargetIndex();
		Align sourceAlign = connection.getSourceAlign();
		Align targetAlign = connection.getTargetAlign();

		TransientGridRef sourceTgr = getSide(sourceAlign).sortedTransientGridRefs.get(sourceIndex);
		TransientGridRef targetTgr = getSide(targetAlign).sortedTransientGridRefs.get(targetIndex);
		int transientId = sourceTgr.getTransientRef();
		
		int sourceComponentId = getSide(sourceAlign).component.getId();
		int sourceComponentRef = (sourceComponentId == activeCouple.getComponent1Id() ? 1 : 2);
		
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

	/**
	 * Resets all transient couples' timestep values to default.
	 * @see TimestepUnit#isTypeCompatibleWith(TimestepUnit)
	 */
	public void resetTimestepValuesForAllTransientCouples() {
		Map<String, Couple> couples = coupling.getCouples();
		
		for (Map.Entry<String, Couple> coupleEntry : couples.entrySet()) {
			List<TransientCouple> transientCouples = coupleEntry.getValue().getTransientCouples();
			
			if (transientCouples != null && !transientCouples.isEmpty()) {
				for (TransientCouple transientCouple : transientCouples) {
					transientCouple.setTimestep(Timestep.getDefault());
				}
			}
		}
		
		if (defaultCouplingParametersDonor != null) {
			defaultCouplingParametersDonor.setTimestep(Timestep.getDefault());
		}
	}
}
