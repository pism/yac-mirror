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
import javax.swing.SwingUtilities;

import model.Connection;
import model.Model;
import util.Align;
import util.ConsoleErrorHandler;
import util.XmlDomHandler;
import util.XmlDomHandlerException;
import xml.Component;
import xml.Coupling;
import xml.DebugMode;
import xml.TimestepUnit;
import xml.Interpolation.AbstractInterpolation;
import xml.Timestep;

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
	 * @param couplingFile
	 *            coupling XML file, can be null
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
			XmlDomHandler domHandler = new XmlDomHandler(couplingFile.getPath());
			coupling = domHandler.buildCoupling();
		} catch (XmlDomHandlerException e) {
			ConsoleErrorHandler.error(e.getMessage());
			return;
		}

		// parsing worked, now load Coupling into GUI
		model.loadCoupling(coupling);
		updateGuiWithCoupling();
		updateGlassPaneWithConnections();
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
	 * @param align
	 *            the side that should be loaded
	 * @param componentFile
	 *            component XML file, can be null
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
			// reset(align);
			goToStateEmpty();
			reset();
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
			componentFile = XmlFileChooser
					.chooseFileOpen(gui.getContentPanel());
		}
		// if file choosing dialog has been canceled by the user
		if (componentFile == null) {
			return;
		}

		Component component;
		try {
			XmlDomHandler domHandler = new XmlDomHandler(
					componentFile.getPath());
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
				model.loadNewCouple();
				goToStateFullyLoaded();
				fileStatus.edit();
			}
			break;
		case RIGHT_LOADED:
			if (align.isLeft()) {
				// RIGHT_LOADED -> FULLY_LOADED
				model.loadNewCouple();
				goToStateFullyLoaded();
				fileStatus.edit();
			}
			break;
		case FULLY_LOADED:
			// FULLY_LOADED -> FULLY_LOADED
			model.loadNewCouple();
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
			// As a last check: 
			// gather all coupling information from the model.
			model.loadCouple();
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
				// As a last check: 
				// gather all coupling information from the model.
				model.loadCouple();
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

		// if target checkbox for couple
		if (model.hasLastSelectedTransient(align.getOther())) {
			Align sourceAlign = align.getOther(); // from there to here
			int sourceIndex = model
					.getLastSelectedTransientPanelIndex(sourceAlign);
			model.setConnection(sourceAlign, sourceIndex, index);
			drawArrow(sourceAlign, align, sourceIndex, index);
			resetLastSelectedTransientPanelIndices();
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
			String transientStandardName = model.getTransientStandardName(
					align, index);
			int connectionsAt = model.getConnectionsAt(align, index).size();
			int transientPanels = getNumberOfTransientPanels(align.getOther(),
					transientStandardName);
			if (connectionsAt < transientPanels) {
				checkCheckBox(align, index);
				return;
			}
		}

		// if unchecked
		resetLastSelectedTransientPanelIndices();
		model.removeConnection(align, index);
		removeArrows(align, index);

		uncheckUnconnectedTransientCheckBoxes(align);
		uncheckUnconnectedTransientCheckBoxes(align.getOther());
		enableAllCheckBoxes();
	}

	public void reactToClickEvent(JPanel parent, Align align, int index) {
		if (state != GuiState.FULLY_LOADED) {
			return;
		}
		if (model.isConnected(align, index)) {
			List<Connection> connections = model.getConnectionsAt(align, index);
			if (connections.size() > 1) {
				// If the user clicked on a TransientPanel that is the source
				// of several connections, we want that no window opens, thus
				// we can just return.
				// TODO: An alternative could be to show a little dialog for
				// the user to choose between those connections.
				return;
			}

			// After the check, we know that there is only 1 element in the
			// list.
			String componentNameLeft = model.getComponentName(Align.LEFT);
			String componentNameRight = model.getComponentName(Align.RIGHT);
			Connection connection = connections.get(0);
			TimestepUnit timestepUnit = model.getTimestepUnit();
			showCouplingDialog(parent, align, index, connection,
					componentNameLeft, componentNameRight, timestepUnit);
		}
	}
	
	public void setCouplingData(Connection connection,
			List<AbstractInterpolation> interpolations) {
		fileStatus.edit();
		model.setCouplingData(connection, interpolations);
	}
	
	public void setCouplingData(Connection connection, Timestep timestep) {
		fileStatus.edit();
		model.setCouplingData(connection, timestep);
	}
	
	public void setCouplingData(Connection connection, Double maskValue,
			DebugMode debugMode, boolean enforceWriteRestart) {
		fileStatus.edit();
		model.setCouplingData(connection, maskValue, debugMode, enforceWriteRestart);
	}

	@Deprecated
	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, List<String> interpolations) {
		fileStatus.edit();
		model.setCouplingData(transientStandardName, grid1, grid2,
				interpolations);
	}

	@Deprecated
	public void setCouplingData(String transientStandardName, String grid1,
			String grid2, int sourceTimestep, int targetTimestep,
			int couplingPeriod, String operation, int lag) {
		fileStatus.edit();
		model.setCouplingData(transientStandardName, grid1, grid2,
				sourceTimestep, targetTimestep, couplingPeriod, operation, lag);
	}

	@Deprecated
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

	private void goToStateEmpty() {
		ConsoleErrorHandler.verbose("GuiState: EMPTY");
		fileStatus = null;
		gui.setMenuFileSaveAsEnabled(false);
		state = GuiState.EMPTY;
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
		// set up component panels, transient panels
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
		componentPanelLeft.doLayout();
		componentPanelRight.doLayout();
	}

	private void updateGlassPaneWithConnections() {
		
		// This has to be done in an extra thread, because the process of 
		// drawing the arrow on the GlassPane has to wait for the panels to 
		// set up the layout and draw themselves. Only after that the 
		// information about the location of the CheckBoxes, that we 
		// need to draw the arrows, will be available.
		SwingUtilities.invokeLater(new Runnable() {			
			@Override
			public void run() {
				// make connections for transient couples
				for (Connection c : model.getConnections()) {
					check(c.getSourceAlign(), c.getSourceIndex());
					check(c.getTargetAlign(), c.getTargetIndex());
					drawArrow(c.getSourceAlign(), c.getTargetAlign(),
							c.getSourceIndex(), c.getTargetIndex());
				}
			}
		});		
	}

	@Deprecated
	private void expandTransientPanel(Align align, int index) {
		gui.getComponentPanel(align).expandTransientPanel(index);
	}

	/**
	 * Resets last selected transient panel. Forgets all memorized previous
	 * selection of transient panels, of both left and right side.
	 */
	private void resetLastSelectedTransientPanelIndices() {
		model.resetLastSelectedTransientPanelIndex(Align.LEFT);
		model.resetLastSelectedTransientPanelIndex(Align.RIGHT);
	}

	/**
	 * Set checkbox at given align and index <i>enabled</i>.
	 * 
	 * @param align
	 *            LEFT or RIGHT
	 * @param index
	 *            of transient panel
	 */
	private void check(Align align, int index) {
		gui.getComponentPanel(align).setCheckBoxChecked(index, true);
	}

	/**
	 * Set checkbox at given align and index <i>disabled</i>.
	 * 
	 * @param align
	 *            LEFT or RIGHT
	 * @param index
	 *            of transient panel
	 */
	private void uncheck(Align align, int index) {
		gui.getComponentPanel(align).setCheckBoxChecked(index, false);
	}

	/**
	 * Uncheck all checkboxes that do not have connections.
	 * 
	 * @param align
	 *            LEFT or RIGHT
	 */
	private void uncheckUnconnectedTransientCheckBoxes(Align align) {
		for (int i = 0; i < model.getSize(align); i++) {
			if (!model.isConnected(align, i)) {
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

	/**
	 * Counts how many transient panels contain given transient standard name at
	 * given align.
	 * 
	 * @param align
	 *            LEFT or RIGHT
	 * @param transientStandardName
	 *            to count
	 * @return number of items with transientStandardName at align
	 */
	private int getNumberOfTransientPanels(Align align,
			String transientStandardName) {
		int number = 0;
		for (int i = 0; i < model.getSize(align); i++) {
			if (model.getTransientStandardName(align, i).equals(
					transientStandardName)) {
				number++;
			}
		}
		return number;
	}

	private Point getCheckBoxPosition(Align align, int index) {
		return gui.getComponentPanel(align).getCheckBoxPosition(index,
				glassPane);
	}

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

	private void removeArrows(Align align, int index) {
		Point position = getCheckBoxPosition(align, index);
		glassPane.removeArrowsAt(position.x, position.y);
	}

	private void showCouplingDialog(JPanel parent, Align align, int index,
			Connection connection, String componentNameLeft,
			String componentNameRight, TimestepUnit timestepUnit) {
		int otherIndex = connection.getIndexAt(align.getOther());
		String gridNameLeft = null, gridNameRight = null;
		if (align.isLeft()) {
			gridNameLeft = model.getGridName(align, index);
			gridNameRight = model.getGridName(align.getOther(), otherIndex);
		} else {
			gridNameRight = model.getGridName(align, index);
			gridNameLeft = model.getGridName(align.getOther(), otherIndex);
		}
		String transientStandardName = model.getTransientStandardName(align,
				index);
		CouplingDialog dialog = new CouplingDialog(connection,
				transientStandardName, gridNameLeft, gridNameRight,
				componentNameLeft, componentNameRight, timestepUnit);
		dialog.pack();
		dialog.setLocationRelativeTo(parent);
		dialog.setVisible(true);
	}
	
}
