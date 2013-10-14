/**
 * 
 */
package controller;

import gui.ComponentPanel;
import gui.ConnectionsGlassPane;
import gui.CouplingGui;
import gui.CouplingGui.DialogOption;
import gui.XmlFileChooser;
import gui.dialog.CouplingDialog;

import java.awt.Point;
import java.io.File;
import java.util.List;

import javax.swing.JPanel;

import model.Connection;
import model.Model;
import util.Align;
import util.ConsoleErrorHandler;
import util.XmlDomHandler;
import util.XmlDomHandlerException;
import xml.Component;
import xml.Coupling;

/**
 * @author teresa
 * 
 */
public class GuiController {

	/** Singleton instance of GuiController */
	private static GuiController instance;

	protected Model model;
	protected GuiState state;
	protected CouplingGui gui;
	protected ConnectionsGlassPane glassPane;
	protected File saveDestination;
	protected FileStatus fileStatus;

	/**
	 * Represents the state the GUI is in.<br>
	 * The GUI will only have its full functionality if it is fully loaded.
	 */
	protected enum GuiState {
		EMPTY, LEFT_LOADED, RIGHT_LOADED, FULLY_LOADED
	}

	/**
	 * Private constructor: hide from outside to prevent creation of several
	 * instances.
	 */
	protected GuiController() {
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
	 * Loads a coupling XML file into the GUI.
	 * 
	 * <p>
	 * If couplingFile is null, a JFileChooser dialog will guide the user to 
	 * select a coupling XML file.
	 * 
	 * @param couplingFile	coupling XML file, can be null
	 */
	public void openCoupling(File couplingFile) {
		
		if (state == GuiState.LEFT_LOADED || state == GuiState.RIGHT_LOADED) {
			DialogOption option = gui.showOverwriteCancelDialog();
			// YES == "Overwrite"
			if (option != DialogOption.YES) {
				return;
			}
			reset();
		}

		if (state == GuiState.FULLY_LOADED) {			
			if (!fileStatus.isSaved()) {
				DialogOption option = gui.showSaveOverwriteCancelDialog();
				// YES = "Save"
				if (option == DialogOption.YES) {
					saveCoupling();
				} 
				// CANCEL = "Cancel"
				else if (option == DialogOption.CANCEL) {
					return;
				}
				// NO = "Overwrite"
			} else {
				DialogOption option = gui.showConfirmChangeDialog();
				// NO = "Cancel"
				if (option == DialogOption.NO) {
					return;
				}
			}
			reset();
		}

		if (couplingFile == null) {
			couplingFile = XmlFileChooser.chooseFileOpen(gui.getContentPanel());
		}
		// if file choosing dialog has been canceled by the user
		if (couplingFile == null) {
			return;
		}
		
		Coupling coupling;
		try {
			XmlDomHandler domHandler = new XmlDomHandler(couplingFile
					.getPath());
			coupling = domHandler.buildCoupling();
		} catch (XmlDomHandlerException e) {
			ConsoleErrorHandler.error(e.getMessage());
			return;
		}
		
		// parsing worked, now load Coupling into GUI
		model.loadCoupling(coupling);
		updateGuiWithCoupling();
		saveDestination = couplingFile;
		ConsoleErrorHandler.verbose("Couple has been loaded into GUI.");
		
		goToStateFullyLoaded();
	}

	/**
	 * Lets the user choose a component XML file and loads it into the GUI at 
	 * the side given by align.
	 * 
	 * <p>
	 * If componentFile is null, JFileChooser dialog will guide user to select a 
	 * file.
	 * 
	 * @param align	the side that should be loaded
	 * @param componentFile	component XML file, can be null
	 */
	public void openComponent(Align align, File componentFile) {
		
		if (state == GuiState.FULLY_LOADED) {
			if (!fileStatus.isSaved()) {
				DialogOption option = gui.showSaveOverwriteCancelDialog();
				// YES = "Save"
				if (option == DialogOption.YES) {
					saveCoupling();
				} 
				// CANCEL = "Cancel"
				else if (option == DialogOption.CANCEL) {
					return;
				}
				// NO = "Overwrite"
			} else {
				DialogOption option = gui.showConfirmChangeDialog();
				// NO = "Cancel"
				if (option == DialogOption.NO) {
					return;
				}
				// YES = "Overwrite"
			}			
			reset(align);
		}
		
		else if (align.isLeft()) {
			// LEFT_LOADED -> LEFT_LOADED
			if (state == GuiState.LEFT_LOADED) {
				DialogOption option = gui.showConfirmChangeDialog();
				// NO = "Cancel"
				if (option == DialogOption.NO) {
					return;
				}
				reset(align);
			}
		} else {
			// RIGHT_LOADED -> RIGHT_LOADED
			if (state == GuiState.RIGHT_LOADED) {
				DialogOption option = gui.showConfirmChangeDialog();
				// NO = "Cancel"
				if (option == DialogOption.NO) {
					return;
				}
				reset(align);
			}
		}

		if (componentFile == null) {
			componentFile = XmlFileChooser.chooseFileOpen(gui
					.getContentPanel());
		}
		// if file choosing dialog has been canceled by the user
		if (componentFile == null) {
			return;
		}
		
		Component component;
		try {
			XmlDomHandler domHandler = new XmlDomHandler(componentFile.getPath());
			component = domHandler.buildComponent();			
		} catch (XmlDomHandlerException e) {
			ConsoleErrorHandler.error(e.getMessage());
			return;
		}
		
		model.loadComponent(component, align);
		updateGuiWithComponent(align);

		switch (state) {
		case EMPTY:
			if (align.isLeft()) {
				// EMPTY -> LEFT_LOADED
				goToStateLeftLoaded(); 
			} else {
				// EMPTY -> RIGHT_LOADED
				goToStateRightLoaded(); 
			}
			break;
		case LEFT_LOADED:
			if (align.isRight()) { 
				// LEFT_LOADED -> FULLY_LOADED
				goToStateFullyLoaded();
				fileStatus.edit();
			}
			break;
		case RIGHT_LOADED:
			if (align.isLeft()) { 
				// RIGHT_LOADED -> FULLY_LOADED
				goToStateFullyLoaded();
				fileStatus.edit();
			}
			break;
		case FULLY_LOADED:
			// FULLY_LOADED -> FULLY_LOADED
			goToStateFullyLoaded();
			fileStatus.edit();
			break;
		default:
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
		fileStatus = new FileStatus(gui);
		try {
			XmlDomHandler.writeCouplingToFile(destination, model.getCoupling());
			fileStatus.save();
		} catch (XmlDomHandlerException e) {
			ConsoleErrorHandler.error(e.getMessage());
			return;
		}
	}

	/**
	 * Save coupling to known file location.<br>
	 * If no file location is set, "save as" dialog will be opened.
	 */
	public void saveCoupling() {
		if (saveDestination == null) {
			saveCouplingAs();
		} else {
			try {
				XmlDomHandler.writeCouplingToFile(saveDestination, 
						model.getCoupling());
				fileStatus.save();
			} catch (XmlDomHandlerException e) {
				ConsoleErrorHandler.error(e.getMessage());
				return;
			}
		}
	}

	public boolean isStateFullyLoaded() {
		return (state == GuiState.FULLY_LOADED);
	}

	public void uncheckAllCheckBoxes(Align align) {
		fileStatus.edit();
		gui.getComponentPanel(align).uncheckAllCheckBoxes();
	}

	public void checkCheckBox(Align align, int index) {
		fileStatus.edit();
		model.setLastSelectedTransientPanelIndex(align, index);
//		uncheckUnconnectedTransientCheckBoxes(align);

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
		fileStatus.edit();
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
		if (state != GuiState.FULLY_LOADED) {
			return;
		}
		fileStatus.edit();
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
		fileStatus.edit();
		model.setCouplingData(transientStandardName, grid1, grid2,
				interpolations);
	}

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, int sourceTimestep, int targetTimestep,
			int couplingPeriod, String operation, int lag) {
		fileStatus.edit();
		model.setCouplingData(transientStandardName, grid1, grid2,
				sourceTimestep, targetTimestep, couplingPeriod, operation, lag);
	}

	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, double maskValue, String outputDoneBy,
			boolean beforeInterpolation, boolean enforceWriteRestart) {
		fileStatus.edit();
		model.setCouplingData(transientStandardName, grid1, grid2, maskValue,
				outputDoneBy, beforeInterpolation, enforceWriteRestart);
	}	
	
	private void reset() {
		ConsoleErrorHandler.warning("Current coupling will be overwritten.");
		model = new Model();
		gui.resetComponentPanels();
		gui.resetGlassPane();
	}
	
	private void reset(Align align) {
		ConsoleErrorHandler.warning("Component on " + align.toString() 
				+ " side will be overwritten.");
		saveDestination = null;
		gui.getComponentPanel(align.getOther()).uncheckAllCheckBoxes();
		gui.resetGlassPane();
	}

	private void goToStateLeftLoaded() {
		ConsoleErrorHandler.verbose("GuiState: LEFT_LOADED");
		gui.setMenuFileSaveAsEnabled(false);
		state = GuiState.LEFT_LOADED;
	}

	private void goToStateRightLoaded() {
		ConsoleErrorHandler.verbose("GuiState: RIGHT_LOADED");
		gui.setMenuFileSaveAsEnabled(false);
		state = GuiState.RIGHT_LOADED;
	}

	private void goToStateFullyLoaded() {
		ConsoleErrorHandler.verbose("GuiState: FULLY_LOADED");
		fileStatus = new FileStatus(gui);
		gui.setMenuFileSaveAsEnabled(true);
		gui.showSettings();
		gui.getComponentPanel(Align.LEFT).setAllCheckBoxesEnabled(true);
		gui.getComponentPanel(Align.RIGHT).setAllCheckBoxesEnabled(true);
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
		gui.getComponentPanel(align).expandTransientPanel(index);
	}

	private void resetLastSelectedTransientPanelIndices() {
		model.resetLastSelectedTransientPanelIndex(Align.LEFT);
		model.resetLastSelectedTransientPanelIndex(Align.RIGHT);
	}

	private void check(Align align, int index) {
		gui.getComponentPanel(align).setCheckBoxChecked(index, true);
	}

	private void uncheck(Align align, int index) {
		gui.getComponentPanel(align).setCheckBoxChecked(index, false);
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
			if (model.getTransientStandardName(align, i).equals(
					transientStandardName)
					&& !model.isConnected(align, i)) {
				gui.getComponentPanel(align).setCheckBoxEnabled(i, true);
			} else {
				gui.getComponentPanel(align).setCheckBoxEnabled(i, false);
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
			gui.getComponentPanel(align).setCheckBoxEnabled(i, false);
		}
	}

	private void enableAllCheckBoxes() {
		gui.getComponentPanel(Align.LEFT).setAllCheckBoxesEnabled(true);
		gui.getComponentPanel(Align.RIGHT).setAllCheckBoxesEnabled(true);
	}

	private Point getCheckBoxPosition(Align align, int index) {
		return gui.getComponentPanel(align).getCheckBoxPosition(index,
				glassPane);
	}

//	@Deprecated
//	private void drawLine(Align sourceAlign, Align targetAlign,
//			int sourceIndex, int targetIndex) {
//		Point sourcePosition = getCheckBoxPosition(sourceAlign, sourceIndex);
//		Point targetPosition = getCheckBoxPosition(targetAlign, targetIndex);
//		glassPane.addLine(sourcePosition.x, sourcePosition.y, targetPosition.x,
//				targetPosition.y);
//		// TODO make arrow
//	}

	private void drawArrow(Align sourceAlign, Align targetAlign,
			int sourceIndex, int targetIndex) {
		Point sourcePosition = getCheckBoxPosition(sourceAlign, sourceIndex);
		Point targetPosition = getCheckBoxPosition(targetAlign, targetIndex);
		if (sourceAlign.isLeft()) {
			glassPane.addArrowLeft(sourcePosition.x, sourcePosition.y,
					targetPosition.x, targetPosition.y);
		} else {
			glassPane.addArrowRight(targetPosition.x, targetPosition.y,
					sourcePosition.x, sourcePosition.y);
		}
	}

	private void removeLines(Align align, int index) {
		Point position = getCheckBoxPosition(align, index);
		glassPane.removeArrowsAt(position.x, position.y);
	}

}
