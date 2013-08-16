/**
 * 
 */
package controller;

import java.awt.Point;
import java.io.File;
import java.util.List;

import javax.swing.JPanel;
import javax.swing.SwingUtilities;

import util.Align;
import util.ConsoleErrorHandler;
import util.XmlDomHandler;
import util.XmlDomHandlerException;
import xml.Component;
import xml.Coupling;
import gui.ComponentPanel;
import gui.ConnectionsGlassPane;
import gui.CouplingGui;
import gui.TransientPanel;
import gui.XmlFileChooser;
import gui.dialog.CouplingDialog;
import model.Connection;
import model.Model;

/**
 * @author teresa
 * 
 */
public class GuiController {

	/** Singleton instance of GuiController */
	private static GuiController instance;

	private Model model;
	private GuiState state;
	private CouplingGui gui;
	private ConnectionsGlassPane glassPane;
	private File saveDestination;

	/**
	 * Represents the state the GUI is in.<br>
	 * The GUI will only have its full functionality if it is fully loaded.
	 */
	private enum GuiState {
		EMPTY, LEFT_LOADED, RIGHT_LOADED, FULLY_LOADED
	}

	/**
	 * Private constructor: hide from outside to prevent creation of several
	 * instances.
	 */
	private GuiController() {
		model = new Model();
		state = GuiState.EMPTY;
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
	 * @param gui
	 *            CouplingGui to register
	 */
	public void registerCouplingGui(CouplingGui gui) {
		if (this.gui == null) {
			this.gui = gui;
			glassPane = gui.getGlassPane();
		}
	}

	/**
	 * TODO: case: overwriting
	 */
	public void openCoupling() {

		if (state != GuiState.EMPTY) {
			// TODO test for being saved
			// TODO warning window
			ConsoleErrorHandler
					.warning("Current coupling will be overwritten.");
			model = new Model();
			// TODO clear GUI
		}

		File couplingFile = XmlFileChooser
				.chooseFileOpen(gui.getContentPanel());
		if (couplingFile == null) {
			return;
		}
		
		try {
			XmlDomHandler domHandler = new XmlDomHandler(couplingFile
					.getPath());
			Coupling coupling = domHandler.buildCoupling();
			model.loadCoupling(coupling);
			updateGuiWithCoupling();
			saveDestination = couplingFile;
		} catch (XmlDomHandlerException e) {
			// TODO sinnvoller, etwas anderes zu machen?
			throw new Error(e);
		}
		
		goToStateFullyLoaded();
	}

	/**
	 * TODO: case: overwriting
	 */
	public void openComponent(Align align) {

		File componentFile = XmlFileChooser.chooseFileOpen(gui
				.getContentPanel());
		if (componentFile == null) {
			// TODO error message
			return;
		}
		
		try {
			XmlDomHandler domHandler = new XmlDomHandler(componentFile.getPath());
			Component component = domHandler.buildComponent();
			model.loadComponent(component, align);
			updateGuiWithComponent(align);
		} catch (XmlDomHandlerException e) {
			// TODO sinnvoller, etwas anderes zu machen?
			throw new Error(e);
		}

		switch (state) {
		case EMPTY:
			if (align.isLeft()) {
				goToStateLeftLoaded(); // EMPTY -> LEFT_LOADED
			} else {
				goToStateRightLoaded(); // EMPTY -> RIGHT_LOADED
			}
			break;
		case LEFT_LOADED:
			if (align.isRight()) { // LEFT_LOADED -> FULLY_LOADED
				goToStateFullyLoaded();
			} // LEFT_LOADED
			break;
		case RIGHT_LOADED:
			if (align.isLeft()) { // RIGHT_LOADED -> FULLY_LOADED
				goToStateFullyLoaded();
			} // RIGHT_LOADED
			break;
		case FULLY_LOADED:
			// TODO warning: save?
			// unload other side
			if (align.isLeft()) {
				goToStateLeftLoaded(); // FULLY_LOADED -> LEFT_LOADED
			} else {
				goToStateRightLoaded(); // FULLY_LOADED -> RIGHT_LOADED
			}
			break;
		default:
			// TODO error
			break;
		}
	}

	/**
	 * Save coupling as new file.
	 */
	public void saveCouplingAs() {
		File destination = XmlFileChooser.chooseFileSave(gui.getContentPanel());
		if (destination == null) {
			return;
		}
		saveDestination = destination;
		try {
			XmlDomHandler.writeCouplingToFile(destination, model.getCoupling());
		} catch (XmlDomHandlerException e) {
			// TODO sinnvoller, etwas anderes zu machen?
			throw new Error(e);
		}
	}

	/**
	 * Save coupling in default location.
	 */
	public void saveCoupling() {
		if (saveDestination == null) {
			saveCouplingAs();
		} else {
			try {
				XmlDomHandler.writeCouplingToFile(saveDestination, 
						model.getCoupling());
			} catch (XmlDomHandlerException e) {
				// TODO sinnvoller, etwas anderes zu machen?
				throw new Error(e);
			}
		}
	}

	public boolean stateFullyLoaded() {
		return (state == GuiState.FULLY_LOADED);
	}

	public void uncheckAllCheckBoxes(Align align) {
		ComponentPanel componentPanel = gui.getComponentPanel(align);
		for (int i = 0; i < model.getSize(align); i++) {
			componentPanel.getTransientPanel(i).uncheck();
		}
	}

	public void checkCheckBox(Align align, int index) {
		model.setLastSelectedTransientPanelIndex(align, index);
		uncheckUnconnectedTransientCheckBoxes(align);

		// if target checkbox for couple
		if (model.hasLastSelectedTransient(align.getOther())) {
			model.setConnection(align, index);
			int sourceIndex = model.getConnection(align, index)
					.getSourceIndex();
			drawArrow(align.getOther(), align, sourceIndex, index);
			resetLastSelectedTransientPanelIndices();
			// expandTransientPanel(align.getOther(),
			// connection.getSourceIndex());
			// enable all checkboxes again
			enableAllCheckBoxes();
		}

		// if source checkbox
		else {
			// disable all but the ones with the same transient standard name
			String transientStandardName = model.getTransientStandardName(
					align, index);
			disableAllCheckBoxesBut(align.getOther(), transientStandardName);
			disableAllCheckBoxesBut(align, index);
		}

		check(align, index);
	}

	public void uncheckCheckBox(Align align, int index) {
		// if source has been checked again
		if (model.isSource(align, index)
				&& model.hasSeveral(align.getOther(), index)) {
			checkCheckBox(align, index);
			return;
		}

		// if unchecked
		resetLastSelectedTransientPanelIndices();
		
		// TODO do not remove connection if source has been checked again
		model.removeConnection(align, index);
		removeLines(align, index);
		uncheckUnconnectedTransientCheckBoxes(align);
		uncheckUnconnectedTransientCheckBoxes(align.getOther());
		enableAllCheckBoxes();
	}

	public void reactToClickEvent(JPanel parent, Align align, int index) {
		if (model.isConnected(align, index)) {
			String left;
			String right;
			Connection connection = model.getConnection(align, index);
			int otherIndex = connection.getConnectedIndex(align).get(0);
			if (align.isLeft()) {
				left = model.getGridName(align, index);
				right = model.getGridName(align.getOther(), otherIndex);
			} else {
				right = model.getGridName(align, index);
				left = model.getGridName(align.getOther(), otherIndex);
			}

			// TODO test: showing up message at boxselect
			// JOptionPane.showMessageDialog(parent, left + " -- " + right +
			// "\n"
			// + "Eggs are not supposed to be green.");

			String transientStandardName = model.getTransientStandardName(
					align, index);
			// TransientCouplingDialog dialog = new
			// TransientCouplingDialog(transientStandardName,
			// left, right);
			CouplingDialog dialog = new CouplingDialog(transientStandardName,
					left, right);
			dialog.pack();
			dialog.setLocationRelativeTo(parent);
			dialog.setVisible(true);
		}
	}

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, List<String> interpolations) {
		model.setCouplingData(transientStandardName, grid1, grid2,
				interpolations);
	}

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, int sourceTimestep, int targetTimestep,
			int couplingPeriod, String operation, int lag) {
		model.setCouplingData(transientStandardName, grid1, grid2,
				sourceTimestep, targetTimestep, couplingPeriod, operation, lag);
	}

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, double maskValue, String outputDoneBy,
			boolean beforeInterpolation, boolean enforceWriteRestart) {
		model.setCouplingData(transientStandardName, grid1, grid2, maskValue,
				outputDoneBy, beforeInterpolation, enforceWriteRestart);
	}

	private TransientPanel getTransientPanel(Align align, int index) {
		return gui.getComponentPanel(align).getTransientPanel(index);
	}

	private Point getPointOnGlassPane(java.awt.Component source,
			Point positionOnSource) {
		return SwingUtilities.convertPoint(source, positionOnSource.x,
				positionOnSource.y, glassPane);
	}

	private void goToStateLeftLoaded() {
		gui.disableMenuFileSave();
		gui.disableMenuFileSaveAs();
		state = GuiState.LEFT_LOADED;
	}

	private void goToStateRightLoaded() {
		gui.disableMenuFileSave();
		gui.disableMenuFileSaveAs();
		state = GuiState.RIGHT_LOADED;
	}

	private void goToStateFullyLoaded() {
		gui.enableMenuFileSave();
		gui.enableMenuFileSaveAs();
		gui.showSettings();
		state = GuiState.FULLY_LOADED;
	}

	private void updateGuiWithComponent(Align align) {
		ComponentPanel componentPanel = gui.getComponentPanel(align);
		componentPanel.setButtonTitle(model.getComponentName(align));
		componentPanel.loadTransientPanels(
				model.getTransientStandardNames(align),
				model.getGridNames(align));
		componentPanel.repaint();
	}

	private void updateGuiWithCoupling() {
		ComponentPanel componentPanelLeft = gui.getComponentPanel(Align.LEFT);
		ComponentPanel componentPanelRight = gui.getComponentPanel(Align.RIGHT);
		componentPanelLeft.setButtonTitle(model.getComponentName(Align.LEFT));
		componentPanelRight.setButtonTitle(model.getComponentName(Align.RIGHT));
		componentPanelLeft.loadTransientPanels(
				model.getTransientStandardNames(Align.LEFT),
				model.getGridNames(Align.LEFT));
		componentPanelRight.loadTransientPanels(
				model.getTransientStandardNames(Align.RIGHT),
				model.getGridNames(Align.RIGHT));
		componentPanelLeft.repaint();
		componentPanelRight.repaint();
	}

	private void expandTransientPanel(Align align, int index) {
		ComponentPanel componentPanel = gui.getComponentPanel(align);
		TransientPanel transientPanel = componentPanel.getTransientPanel(index);
		transientPanel.expand();
	}

	private void resetLastSelectedTransientPanelIndices() {
		model.resetLastSelectedTransientPanelIndex(Align.LEFT);
		model.resetLastSelectedTransientPanelIndex(Align.RIGHT);
	}

	private void check(Align align, int index) {
		getTransientPanel(align, index).check();
	}

	private void uncheck(Align align, int index) {
		getTransientPanel(align, index).uncheck();
	}

	/**
	 * Uncheck all checkboxes, but the last selected one.
	 * 
	 * @param align
	 */
	private void uncheckUnconnectedTransientCheckBoxes(Align align) {
		int lastSelected = model.getLastSelectedTransientPanelIndex(align);
		for (int i = 0; i < model.getSize(align); i++) {
			if (!model.isConnected(align, i) && i != lastSelected) {
				uncheck(align, i);
			}
		}
	}

	/**
	 * Disables all CheckBoxes on side align but the ones that have the given
	 * transient standard name.
	 * 
	 * @param align
	 *            LEFT or RIGHT
	 * @param transientStandardName
	 */
	private void disableAllCheckBoxesBut(Align align,
			String transientStandardName) {
		for (int i = 0; i < model.getSize(align); i++) {
			TransientPanel transientPanel = getTransientPanel(align, i);
			if (model.getTransientStandardName(align, i).equals(
					transientStandardName)
					&& !model.isConnected(align, i)) {
				transientPanel.enableCheckBox();
			} else {
				transientPanel.disableCheckBox();
			}
		}
	}

	/**
	 * Disables all CheckBoxes on side align but the one at index.
	 * 
	 * @param align
	 * @param index
	 */
	private void disableAllCheckBoxesBut(Align align, int index) {
		for (int i = 0; i < model.getSize(align); i++) {
			if (i == index) {
				continue;
			}
			getTransientPanel(align, i).disableCheckBox();
		}
	}

	private void enableAllCheckBoxes() {
		for (int i = 0; i < model.getSize(Align.LEFT); i++) {
			ComponentPanel componentPanel = gui.getComponentPanel(Align.LEFT);
			componentPanel.getTransientPanel(i).enableCheckBox();
		}
		for (int i = 0; i < model.getSize(Align.RIGHT); i++) {
			ComponentPanel componentPanel = gui.getComponentPanel(Align.RIGHT);
			componentPanel.getTransientPanel(i).enableCheckBox();
		}
	}

	private Point getCheckBoxPosition(Align align, int index) {
		ComponentPanel componentPanel = gui.getComponentPanel(align);
		TransientPanel transientPanel = componentPanel.getTransientPanel(index);
		Point transientPanelPoint = transientPanel.getCheckBoxPosition();
		Point glassPanePoint = getPointOnGlassPane(transientPanel,
				transientPanelPoint);
		return glassPanePoint;
	}

	@Deprecated
	private void drawLine(Align sourceAlign, Align targetAlign,
			int sourceIndex, int targetIndex) {
		Point sourcePosition = getCheckBoxPosition(sourceAlign, sourceIndex);
		Point targetPosition = getCheckBoxPosition(targetAlign, targetIndex);
		glassPane.addLine(sourcePosition.x, sourcePosition.y, targetPosition.x,
				targetPosition.y);
		// TODO make arrow
	}

	private void drawArrow(Align sourceAlign, Align targetAlign,
			int sourceIndex, int targetIndex) {
		Point sourcePosition = getCheckBoxPosition(sourceAlign, sourceIndex);
		Point targetPosition = getCheckBoxPosition(targetAlign, targetIndex);
		glassPane.addArrow(sourcePosition.x, sourcePosition.y,
				targetPosition.x, targetPosition.y);
	}

	private void removeLines(Align align, int index) {
		Point position = getCheckBoxPosition(align, index);
		glassPane.removeLinesAt(position.x, position.y);
	}

}
