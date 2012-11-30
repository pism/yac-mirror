package gui;

import java.awt.Point;
import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;

import javax.swing.JFileChooser;
import javax.swing.SwingUtilities;

import util.Align;
import util.XmlDomHandler;
import xml.Component;
import xml.Coupling;

/**
 * TODO: state behavior
 * 
 * GuiController holds the Coupling model and acts as central controller that 
 * manipulates the GUI according to the model state and vice versa.<br><br>
 * 
 * This class is a singleton, that is there will only be 1 instance of it. It 
 * can be accessed via the static method {@link #getInstance()}.
 */
public class GuiController {
	
	private static final int NONE = -1;
	
	/** Singleton instance of GuiController */
	private static GuiController instance;
	
	private CouplingGui couplingGui;
	private GuiState state;
	private ConnectionsGlassPane glassPane;
	private Coupling couplingModel;
	private Half left;
	private Half right;
	
	/**
	 * Represents the state the GUI is in.<br>
	 * The GUI will only have its full functionality if it is fully loaded.
	 */
	private enum GuiState {
		EMPTY, LEFT_LOADED, RIGHT_LOADED, FULLY_LOADED
	}
	
	/**
	 * One half of the 2 sides of the coupling.<br> 
	 * Contains objects that appear on each side of the coupling.
	 */
	public class Half {
		private Component component;
		private List<Integer> ids;
		private List<String> transientStandardNames;
		private List<Connector> connections;
		private int lastSelected;
		
		public Component getComponent() {
			return component;
		}
		public List<Integer> getIds() {
			return ids;
		}
		public List<String> getTransientStandardNames() {
			return transientStandardNames;
		}
		public List<Connector> getConnections() {
			return connections;
		}
		public int getLastSelected() {
			return lastSelected;
		}
		public int getSize() {
			return transientStandardNames.size();
		}
	}
	
	/**
	 * Each transient has an assigned Connector that keeps track of if this one 
	 * is connected to another transient on the other component.
	 */
	public class Connector {		
		private Connector connection;
		private int index;
		private int id;
		
		public Connector(int index, int id) {
			this.index = index;
			this.id = id;
		}
		public int getId() {
			return id;
		}
		public void connect(Connector connection) {
			this.connection = connection;
		}		
		public boolean isConnected() {
			return (connection != null);
		}		
		public void disconnect() {
			connection = null;
		}
		public Connector getConnection() {
			return connection;
		}
	}
	
	/**
	 * Private constructor: hide from outside to prevent creation of several
	 * instances.
	 */
	private GuiController() {
		state = GuiState.EMPTY;
		glassPane = new ConnectionsGlassPane();
		left = new Half();
		right = new Half();
	}
	
	/**
	 * @return singleton instance of GuiController
	 */
	public static GuiController getInstance() {
		if (instance == null) {
			instance = new GuiController();
		}
		return instance;
	}
	
	/**
	 * Registers CouplingGui if not already present.
	 * 
	 * @param gui CouplingGui to register
	 */
	public void registerCouplingGui(CouplingGui gui) {
		if (couplingGui == null) {
			couplingGui = gui;
		}
	}
	
	/**
	 * @return true if a CouplingGui has been registered
	 */
	public boolean isGuiRegistered() {
		return (couplingGui != null);
	}
	
	/**
	 * @return ConnectionsGlassPane for registering it at GUI
	 */
	public ConnectionsGlassPane getGlassPane() {
		return glassPane;
	}
	
	/**
	 * Sets ConnectionsGlassPane visible.
	 */
	public void setGlassPaneVisible() {
		glassPane.setVisible(true);
	}
	
	/**
	 * Draws line on GlassPane (upper transparent layer).
	 * 
	 * This line is the connection of two transients. If the line is drawn, 
	 * these two transients will build a transient couple.
	 * 
	 * The points specify the location of the CheckBox of the transient.
	 * 
	 * @param x1	x value of start point
	 * @param y1	y value of start point
	 * @param x2	x value of end point
	 * @param y2	y value of end point
	 */
	private void drawLine(int x1, int y1, int x2, int y2) {
		glassPane.addLine(x1, y1, x2, y2);
	}
	
	/**
	 * Removes line from glass page (upper transparent layer) that starts or 
	 * ends in given point.
	 * 
	 * @param x		x value of start or end point
	 * @param y		y value of start or end point
	 */
	private void removeLine(int x, int y) {
		glassPane.removeLinesAt(x, y);
	}
	
	/**
	 * Draws line on GlassPane, from TransientPanel given by align and index to 
	 * its connected TransientPanel.
	 * 
	 * @param thisSide 	LEFT or RIGHT
	 * @param thisIndex index of TransientPanel
	 */
	private void drawLineFromTransientToConnected(Align thisSide, 
			int thisIndex) {
		Point thisPosition = getCheckBoxPosition(thisSide, thisIndex);
		Connector thisConnector = getHalf(thisSide).connections.get(thisIndex);
		int thatIndex = thisConnector.connection.index;
		Point thatPosition = getCheckBoxPosition(thisSide.getOther(), thatIndex);
		drawLine(thisPosition.x, thisPosition.y, thatPosition.x, 
				thatPosition.y);
	}
	
	/**
	 * Removes line from GlassPane that starts or ends at the CheckBox position 
	 * of the TransientPanel on the given side at given index.
	 * 
	 * @param thisSide	LEFT or RIGHT
	 * @param thisIndex index of TransientPanel
	 */
	private void removeLineFromTransientToConnected(Align thisSide, 
			int thisIndex) {
		Point thisPosition = getCheckBoxPosition(thisSide, thisIndex);
		removeLine(thisPosition.x, thisPosition.y);
	}
	
	/**
	 * Gets the position of the CheckBox of the TransientPanel on given side at 
	 * given index.<br>
	 * 
	 * @param align LEFT or RIGHT
	 * @param index index of TransientPanel
	 * @return position relative to GlassPane
	 */
	private Point getCheckBoxPosition(Align align, int index) {
		ComponentPanel componentPanel = couplingGui.getComponentPanel(align);
		TransientPanel transientPanel = componentPanel.getTransientPanel(index);
		return transientPanel.getCheckBoxPosition();
	}
	
	/**
	 * Converts point on source to point on GlassPane.
	 * 
	 * @param source AWT element with point
	 * @param x	coordinate of point
	 * @param y coordinate of point
	 * @return Point on GlassPane
	 */
	public Point getPointOnGlassPane(java.awt.Component source, int x, int y) {
		return SwingUtilities.convertPoint(source, x, y, 
				couplingGui.getGlassPane());
	}
	
	/**
	 * Unchecks all checkboxes of TransientPanels of the side given by align, 
	 * exept the one at given index.<br>
	 * 
	 * @param align LEFT or RIGHT
	 * @param index uncheck all but this
	 */
	public void uncheckOtherTransientCheckBoxes(Align align, int index) {
		if (!guiStateisFullyLoaded()) return;
		ComponentPanel componentPanel = couplingGui.getComponentPanel(align);
		for (int i = 0; i < getHalf(align).getSize(); i++) {
			if (i == index) continue;
			if (!getHalf(align).connections.get(i).isConnected()) {				
				componentPanel.getTransientPanel(i).uncheck();
			}
		}
	}
	
	public void uncheckTransientCheckBoxes(Align align) {
		if (!guiStateisFullyLoaded()) return;
		ComponentPanel componentPanel = couplingGui.getComponentPanel(align);
		for (int i = 0; i < getHalf(align).getSize(); i++) {
			if (!getHalf(align).connections.get(i).isConnected()) {				
				componentPanel.getTransientPanel(i).uncheck();
			}
		}
	}
	
	public void uncheckAll(Align align) {
		ComponentPanel componentPanel = couplingGui.getComponentPanel(align);
		for (int i = 0; i < getHalf(align).getSize(); i++) {			
			componentPanel.getTransientPanel(i).uncheck();
		}
	}
	
	/**
	 * @param align LEFT or RIGHT
	 * @return true if component of given side has a selected transient
	 */
	public boolean hasSelectedTransient(Align align) {
		if (!guiStateisFullyLoaded()) {
			throw new Error("GUI state is not fully loaded.");
		}
		if (align.isLeft()) {
			return (left.lastSelected != NONE);
		}
		// else
		return (right.lastSelected != NONE);
	}
	
	/**
	 * Checks if transient on given side at given index has a connection.<br>
	 * 
	 * @param align LEFT or RIGHT
	 * @param index index of TransientPanel
	 * @return true if transient has a connection
	 */
	public boolean isConnectedTransient(Align align, int index) {
		if (!guiStateisFullyLoaded()) {
			throw new Error("GUI state is not fully loaded.");
		}
		if (align.isLeft()) {
			return left.connections.get(index).isConnected();
		}
		// else
		return right.connections.get(index).isConnected();
	}
	
	/**
	 * Saves the index of the last selected transient on given side at given 
	 * index.<br>
	 * 
	 * @param align LEFT or RIGHT
	 * @param index of last selected transient
	 */
	public void setLastSelectedTransient(Align align, int index) {
		if (!guiStateisFullyLoaded()) return;
		if (align.isLeft()) {
			left.lastSelected = index;
		} else {
			right.lastSelected = index;
		}
	}
	
	/**
	 * Sets last selected transient property of each side to {@link #NONE}.
	 */
	public void resetSelectedTransients() {
		left.lastSelected = NONE;
		right.lastSelected = NONE;
	}
	
	/**
	 * Set up a connection from transient on given side at given index with the 
	 * last selected transient of the other side.<br><br>
	 * 
	 * Draws line on GlassPane between connected CheckBoxes.<br>
	 * 
	 * @param thisSide LEFT or RIGHT
	 * @param thisIndex index of TransientPanel
	 */
	public void connectTransientToOtherSide(Align thisSide, int thisIndex) {
		if (!guiStateisFullyLoaded()) return;
		int thatIndex = getLastSelected(thisSide.getOther());
		Align thatSide = thisSide.getOther();
		Connector thisConnector = getHalf(thisSide).connections.get(thisIndex);
		Connector thatConnector = getHalf(thatSide).connections.get(thatIndex);
		thisConnector.connect(thatConnector);
		thatConnector.connect(thisConnector);
		drawLineFromTransientToConnected(thisSide, thisIndex);
	}
	
	/**
	 * Remove the connection involving transient on given side at given 
	 * index.<br><br>
	 * 
	 * Removes line on GlassPane that connected the two CheckBoxes.
	 * 
	 * @param thisSide LEFT or RIGHT
	 * @param thisIndex index of TransientPanel
	 */
	public void disconnectTransient(Align thisSide, int thisIndex) {
		if (!guiStateisFullyLoaded()) return;
		Connector thisConnector = getHalf(thisSide).connections.get(thisIndex);
		thisConnector.connection.disconnect();
		thisConnector.disconnect();
		removeLineFromTransientToConnected(thisSide, thisIndex);
	}
	
	/**
	 * Loads data model from given component XML file, and updates GUI of given 
	 * target ComponentPanel.
	 * 
	 * @param componentXmlFile must validate against component.xsd
	 * @param target ComponentPanel to be updated
	 * @param align LEFT or RIGHT
	 */
	public void loadComponentIntoComponentPanel(File componentXmlFile, 
			ComponentPanel target, Align align) {
		XmlDomHandler handler = new XmlDomHandler(componentXmlFile.getPath());
		Component component = handler.buildComponent();
		if (align.isLeft()) {
			fillHalfWithDataFromComponent(left, component);
		} else {
			fillHalfWithDataFromComponent(right, component);
		}
		
		switch (state) {
		case EMPTY:
			if (align.isLeft()) {
				goToStateLeftLoaded();
			} else {
				goToStateRightLoaded();
			}
			break;
		case LEFT_LOADED:
			if (align.isRight()) {
				updateCoupling(left.component, right.component);
				goToStateFullyLoaded();
			} // else no state change
			break;
		case RIGHT_LOADED:
			if (align.isLeft()) {
				updateCoupling(left.component, right.component);
				goToStateFullyLoaded();
			} // else no state change
			break;
		case FULLY_LOADED:
			if (align.isLeft()) {
				goToStateLeftLoaded();
			} else {
				goToStateRightLoaded();
			}
			break;
		default:
			break;
		}
		
		target.repaint();
	}

	/**
	 * Creates new Coupling from given components.
	 * 
	 * <br>
	 * Old coupling model will be overridden with the new data. Coupling 
	 * information will be lost.
	 * 
	 * @param component1 Component validating against component.xsd
	 * @param component2 Component validating against component.xsd
	 */
	private void updateCoupling(Component component1, Component component2) {
		couplingModel = new Coupling(component1, component2);
	}
	
	/**
	 * Get the right or left component model.
	 * 
	 * @param align LEFT or RIGHT
	 * @return Component model according to align
	 */
	public Component getComponentModel(Align align) {
		return align.isLeft() ? left.component : right.component;
	}
	
	/**
	 * Checks if both sides have loaded components.
	 * 
	 * @return true if state is FULLY_LOADED
	 */
	public boolean guiStateisFullyLoaded() {
		return (state == GuiState.FULLY_LOADED);
	}
	
	public void saveCoupling() {
		File destination = null;
		JFileChooser fileChooser = new JFileChooser();
		if (fileChooser.showSaveDialog(couplingGui) == JFileChooser.
				APPROVE_OPTION) {
			// TODO save as .xml
			destination = fileChooser.getSelectedFile();
		}
		XmlDomHandler.saveCurrentCoupling(destination, left, right);
	}
	
	public void saveTempCoupling() {
		// TODO
	}
	
	/**
	 * Checks if LEFT_LOADED prerequisites are fulfilled, clears coupling and 
	 * right, and switches state to LEFT_LOADED.
	 */
	private void goToStateLeftLoaded() {
		if (left == null || left.component == null
				|| left.transientStandardNames == null) {
			throw new Error(
					"State switch to LEFT_LOADED: left should be complete but is not.");
		}
		clearCouplingModel();
		right = new Half();
		state = GuiState.LEFT_LOADED;
	}
	
	/**
	 * Checks if RIGHT_LOADED prerequisites are fullfilled, clears coupling and 
	 * left, and switches state to RIGHT_LOADED.
	 */
	private void goToStateRightLoaded() {
		if (right == null || right.component == null
				|| right.transientStandardNames == null) {
			throw new Error(
					"State switch to RIGHT_LOADED: right should be complete but is not.");
		}
		clearCouplingModel();
		left = new Half();
		state = GuiState.RIGHT_LOADED;
	}
	
	/**
	 * Checks if FULLY_LOADED prerequisites are fullfilled, and switches state 
	 * to FULLY_LOADED.
	 */
	private void goToStateFullyLoaded() {
		if (couplingModel == null) {
			throw new Error(
					"State switch to FULLY_LOADED: couplingModel should be complete but is not.");
		}
		state = GuiState.FULLY_LOADED;
	}
	
	private void clearCouplingModel() {
		couplingModel = null;
	}
	
	/**
	 * Fills given Half with data from given Component.<br>
	 * 
	 * @param half to fill with data
	 * @param component containing the data
	 */
	private void fillHalfWithDataFromComponent(Half half, Component component) {
		half.component = component;
		half.ids = getTransientIds(component);
		half.transientStandardNames = getTransientStandardNames(component);
		int size = half.transientStandardNames.size();
		half.connections = new ArrayList<Connector>(size);
		for (int i = 0; i < size; i++) {
			half.connections.add(i, new Connector(i, half.ids.get(i)));
		}
		half.lastSelected = NONE;
	}
	
	private Half getHalf(Align align) {
		return (align.isLeft()) ? left : right;
	}
	
	private int getLastSelected(Align align) {
		return (align.isLeft()) ? left.lastSelected : right.lastSelected;
	}
	
	/**
	 * TODO test<br>
	 * 
	 * Gets transient standard names of all transients in component and returns 
	 * it as a list sorted by their transient IDs.
	 * 
	 * @param component has to validate against component.xsd
	 * @return transient standard names sorted by transient IDs
	 */
	private static List<String> getTransientStandardNames(Component component) {
		List<String> transientStandardNames = new ArrayList<String>();
		Map<Integer, String> transients = component.getTransients();
		List<Integer> keys = new ArrayList<Integer>(transients.keySet());
		Collections.sort(keys);
		for (Integer key : keys) {
			String transientStandardName = transients.get(key);
			transientStandardNames.add(transientStandardName);
		}
		return transientStandardNames;
	}
	
	private static List<Integer> getTransientIds(Component component) {
		Map<Integer, String> transients = component.getTransients();
		List<Integer> keys = new ArrayList<Integer>(transients.keySet());
		Collections.sort(keys);
		return keys;
	}

}
