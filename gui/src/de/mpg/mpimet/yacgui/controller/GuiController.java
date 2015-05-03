/**
 * 
 */
package de.mpg.mpimet.yacgui.controller;

import java.io.File;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.SwingUtilities;

import de.mpg.mpimet.yacgui.model.Connection;
import de.mpg.mpimet.yacgui.model.Model;
import de.mpg.mpimet.yacgui.model.Model.CouplingData;
import de.mpg.mpimet.yacgui.ui.ComponentPanel;
import de.mpg.mpimet.yacgui.ui.ConnectionsGlassPane;
import de.mpg.mpimet.yacgui.ui.CouplingGui;
import de.mpg.mpimet.yacgui.ui.CouplingGui.DialogOption;
import de.mpg.mpimet.yacgui.ui.SettingsPanel;
import de.mpg.mpimet.yacgui.ui.TransientPanel;
import de.mpg.mpimet.yacgui.ui.XmlFileChooser;
import de.mpg.mpimet.yacgui.ui.dialog.CouplingDialog;
import de.mpg.mpimet.yacgui.utils.Align;
import de.mpg.mpimet.yacgui.utils.ConsoleErrorHandler;
import de.mpg.mpimet.yacgui.utils.XmlDomHandler;
import de.mpg.mpimet.yacgui.utils.XmlDomHandlerException;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Coupling;
import de.mpg.mpimet.yacgui.xml.DebugMode;
import de.mpg.mpimet.yacgui.xml.Timestep;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;

/**
 * Main controller  including most of the logic to build a couple from two components
 * 
 * @author Teresa Holfeld, Maxim Yastremsky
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
	
	private List<Connection> selectedConnections;

	/**
	 * Represents the state the GUI is in.<br>
	 * The GUI will only have its full functionality if it is fully loaded.
	 */
	protected enum GuiState {
		EMPTY,
		LEFT_LOADED,
		RIGHT_LOADED,
		FULLY_LOADED;
	}

	protected GuiController() {
		model = new Model();
		state = GuiState.EMPTY;
		selectedConnections = new ArrayList<>();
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
		
		saveFileInfo(couplingFile);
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

				if (option == DialogOption.YES) {
					saveCoupling();
				} else if (option == DialogOption.CANCEL) {
					return;
				}
				// NO = "Overwrite"
			} else {
				DialogOption option = gui.showConfirmChangeDialog();

				if (option == DialogOption.NO) {
					return;
				}
				// YES = "Overwrite"
			}
			// reset(align);
			goToStateEmpty();
			reset();
		
		} else if (align.isLeft()) {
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
			componentFile = XmlFileChooser.chooseFileOpen(gui.getContentPanel());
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
		
		if (model.getCoupling().getComponents().size() > 0) {
			Map<Integer, Component> componentsMap = model.getCoupling().getComponents();
			
			for (Map.Entry<Integer, Component> entry : componentsMap.entrySet()) {
				
				if (entry.getValue().getName().equals(component.getName())) {
					JOptionPane.showMessageDialog(gui, "The name of chosen component is identical to one of "
							+ "the components loaded before.\nPlease load new component.", "Warning", JOptionPane.WARNING_MESSAGE);
					return;
				}
			}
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
	 * TODO: to think about refactoring of this similar two methods
	 * Save coupling as new file.
	 */
	public void saveCouplingAs() {
		File destination = XmlFileChooser.chooseFileSave(gui.getContentPanel());
		if (destination == null) {
			return;
		}
		saveFileInfo(destination);
		fileStatus = new FileStatus(gui);
		try {
			model.getCoupling().setDates(gui.getSettingsPanel().getDates());
			model.getCoupling().setStdoutRedirect(gui.getSettingsPanel().isStdoutRedirect());
			model.getCoupling().setRootRedirect(gui.getSettingsPanel().isRootRedirect());
			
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
				model.getCoupling().setDates(gui.getSettingsPanel().getDates());
				model.getCoupling().setStdoutRedirect(gui.getSettingsPanel().isStdoutRedirect());
				model.getCoupling().setRootRedirect(gui.getSettingsPanel().isRootRedirect());

				XmlDomHandler.writeCouplingToFile(saveDestination, model.getCoupling());
				
				fileStatus.save();
			} catch (XmlDomHandlerException e) {
				ConsoleErrorHandler.error(e.getMessage());
				return;
			}
		}
	}
	
	public void setTimestepUnit(TimestepUnit unit) {
		model.getCoupling().setTimestepUnit(unit);
	}

	public boolean isStateFullyLoaded() {
		return (state == GuiState.FULLY_LOADED);
	}

	public void uncheckAllCheckBoxes(Align align) {
		fileStatus.edit();
		gui.getComponentPanel(align).uncheckAllCheckBoxes();
	}

	/**
	 * @param align
	 * @param index	 TODO: add java doc here
	 */
	public void checkCheckBox(Align align, int index) {
		fileStatus.edit();
		model.setLastSelectedTransientPanelIndex(align, index);

		if (!model.hasLastSelectedTransient(align.getOther())) { // if source (first from two) checkbox

			//disable all other at the same side
			disableAllCheckBoxesBut(align, index);

			// disable all but the ones with the same transient standard name and the same col. size
			String transientStandardName = model.getTransientStandardName(align, index);
			int collectionSize = model.getCollectionSize(align, index);
			disableAllCheckBoxesBut(align.getOther(), transientStandardName, collectionSize);
		
		} else { // if target (the second) checkbox for a couple
			
			Align sourceAlign = align.getOther(); // from there to here
			int sourceIndex = model.getLastSelectedTransientPanelIndex(sourceAlign);
			Connection connection = model.setConnection(sourceAlign, sourceIndex, index);
			
			glassPane.addConnectionArrow(connection);
			pairTransientPanels(connection);
			
			resetLastSelectedTransientPanelIndices();
			enableAllCheckBoxes();
		}
	}

	private void pairTransientPanels(Connection c) {
		TransientPanel panel1 = gui.getComponentPanel(c.getSourceAlign()).getTransientPanel(c.getSourceIndex()); 
		TransientPanel panel2 = gui.getComponentPanel(c.getTargetAlign()).getTransientPanel(c.getTargetIndex());
		
		panel1.setPairedWith(panel2);
		panel2.setPairedWith(panel1);
	}
	
	private void unpairTransientPanels(Align align, int index) {
		TransientPanel panel1 = gui.getComponentPanel(align).getTransientPanel(index); 
		TransientPanel panel2 = panel1.getPairedPanel();
		
		panel1.setPairedWith(null);
		panel2.setPairedWith(null);
	}

	public void uncheckCheckBox(Align align, int index) {
		fileStatus.edit();
		
		if (model.isConnected(align, index)) {
		
			// if source has been checked again
			if (model.isSource(align, index) && model.hasSeveral(align.getOther(), index)) {
				
				String transientStandardName = model.getTransientStandardName(align, index);
				
				int connectionsAt = model.getConnectionsAt(align, index).size();
				int transientPanels = getNumberOfTransientPanels(align.getOther(), transientStandardName);
				
				if (connectionsAt < transientPanels) {
					checkCheckBox(align, index);
					return;
				}
			}

			List<Connection> connections = model.getConnectionsAt(align, index);
			Connection connection = connections.get(0);
			
			if (selectedConnections.contains(connection)) { 
				selectedConnections.remove(connection);
			}
			
			model.removeConnection(align, index);
			
			glassPane.removeArrowForTransient(align, index);
			unpairTransientPanels(align, index);

			uncheckUnconnectedTransientCheckBoxes(align);
			uncheckUnconnectedTransientCheckBoxes(align.getOther());
		}
		
		resetLastSelectedTransientPanelIndices();
		enableAllCheckBoxes();
	}

	public void onTransientPanelDoubleClick(TransientPanel transPanel) {
		if (state != GuiState.FULLY_LOADED) {
			return;
		}
		
		Align align = transPanel.getAlign();
		int index = transPanel.getIndex();
		
		if (model.isConnected(align, index)) {
			List<Connection> connections = model.getConnectionsAt(align, index);
			Connection connection = connections.get(0);
			
			//if the user double-clicked any connection not selected already, 
			// then clear the list and add only this new connection.
			if (!selectedConnections.contains(connection)) { 
				clearSelectedTransients();

				selectedConnections.add(connection);
				setTransientsSelectedState(true, align, index);
			}

			showCouplingDialog(connection, model.getTimestepUnit());
		}
	}
	
	private void showCouplingDialog(Connection clickedConnection, TimestepUnit timestepUnit) {
		
		StringBuilder dialogCaption = new StringBuilder();
		StringBuilder dialogDescription = new StringBuilder();
		
		for (Connection con : selectedConnections) {
			if (dialogCaption.length() != 0) {
				dialogCaption.append(", ");
				dialogDescription.append("\n");
			}
			
			String transientName = model.getTransientStandardName(con.getSourceAlign(), con.getSourceIndex()); 
			dialogCaption.append(transientName);

			dialogDescription.append(transientName).append(" (");
			dialogDescription.append(model.getGridName(con.getSourceAlign(), con.getSourceIndex()));
			dialogDescription.append(" -> ");
			dialogDescription.append(model.getGridName(con.getTargetAlign(), con.getTargetIndex()));
			dialogDescription.append(")");
		}
		
		dialogCaption.insert(0, "Coupling for ");
		dialogDescription.insert(0, "Coupling parameters for:\n");
		
		CouplingData couplingData = model.getCouplingData(clickedConnection);
		
		CouplingDialog dialog = new CouplingDialog(dialogCaption.toString(), dialogDescription.toString(),
				clickedConnection, timestepUnit, couplingData);
		dialog.setLocationRelativeTo(gui);
		dialog.setVisible(true);
	}

	private void clearSelectedTransients() {
		for (Connection c : selectedConnections) {
			setTransientsSelectedState(false, c.getSourceAlign(), c.getSourceIndex());
		}
		selectedConnections.clear();
	}

	/**
	 * Method to manage selecting of transient panels for which connections later
	 * can be edited
	 * 
	 * @param transPanel - transient panel that was clicked
	 * @param controlDown - whether the control button was pressed
	 */
	public void onTransientPanelSingleClick(TransientPanel transPanel, boolean controlDown) {
		
		if (state != GuiState.FULLY_LOADED) {
			return;
		}
		
		Align align = transPanel.getAlign();
		int index = transPanel.getIndex();
		
		if (!controlDown) {
			clearSelectedTransients();
		}
		
		if (model.isConnected(align, index)) {
			List<Connection> connections = model.getConnectionsAt(align, index);
			Connection connection = connections.get(0);
			
			selectedConnections.add(connection);
			setTransientsSelectedState(true, align, index);
		}
	}
	
	private void setTransientsSelectedState(boolean selected, Align align, int index) {
		TransientPanel panel1 = gui.getComponentPanel(align).getTransientPanel(index); 
		TransientPanel panel2 = panel1.getPairedPanel();
		
		panel1.setSelectedState(selected);
		panel2.setSelectedState(selected);
	}

	public void setCouplingData(boolean useSourceMask, boolean useTargetMask,
			List<Interpolation> interpolations) {
		fileStatus.edit();
		
		for (Connection con : selectedConnections) {
			
			con.setHavingInterpolations(!interpolations.isEmpty());
			model.setCouplingData(con, useSourceMask, useTargetMask, interpolations);
			glassPane.updateConnectionArrow(con);
		}
	}
	
	public void setCouplingData(Timestep timestep) {
		fileStatus.edit();
		
		for (Connection con : selectedConnections) {
			model.setCouplingData(con, timestep);
		}
	}
	
	public void setCouplingData(Double maskValue, DebugMode debugMode, boolean enforceWriteRestart) {
		fileStatus.edit();
		
		for (Connection con : selectedConnections) {
			model.setCouplingData(con, maskValue, debugMode, enforceWriteRestart);
		}
	}
	
	private void reset() {
		ConsoleErrorHandler.warning("Current coupling will be overwritten.");
		model = new Model();
		gui.resetComponentPanels();
		gui.resetGlassPane();
	}

	private void reset(Align align) {
		ConsoleErrorHandler.warning("Component on " + align.toString() + " side will be overwritten.");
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
		gui.getComponentPanel(Align.LEFT).setAllCheckBoxesEnabled(true);
		gui.getComponentPanel(Align.RIGHT).setAllCheckBoxesEnabled(true);
		state = GuiState.FULLY_LOADED;
	}
	
	private void saveFileInfo(File file) {
		saveDestination = file;
		gui.setHint(file.getName());
	}

	private void updateGuiWithComponent(Align align) {
		ComponentPanel componentPanel = gui.getComponentPanel(align);
		componentPanel.setButtonTitle(model.getComponentName(align));
		componentPanel.loadTransientPanels(model.getTransientStandardNames(align), 
				model.getGridNames(align), model.getCollectionSizeArray(align));
		componentPanel.repaint();
	}

	private void updateGuiWithCoupling() {
		// set up component panels, transient panels
		ComponentPanel componentPanelLeft = gui.getComponentPanel(Align.LEFT);
		ComponentPanel componentPanelRight = gui.getComponentPanel(Align.RIGHT);
		
		componentPanelLeft.setButtonTitle(model.getComponentName(Align.LEFT));
		componentPanelRight.setButtonTitle(model.getComponentName(Align.RIGHT));
		
		componentPanelLeft.loadTransientPanels(model.getTransientStandardNames(Align.LEFT),
				model.getGridNames(Align.LEFT), model.getCollectionSizeArray(Align.LEFT));
		componentPanelRight.loadTransientPanels(model.getTransientStandardNames(Align.RIGHT),
				model.getGridNames(Align.RIGHT), model.getCollectionSizeArray(Align.RIGHT));
		
		componentPanelLeft.doLayout();
		componentPanelRight.doLayout();
		
		componentPanelLeft.repaint();
		componentPanelRight.repaint();
		
		SettingsPanel settingsPanel = gui.getSettingsPanel();
		settingsPanel.setSettingsValue(model.getCoupling().getDates(), model.getCoupling().getTimestepUnit(),
				model.getCoupling().isStdoutRedirect(), model.getCoupling().isRootRedirect());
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
					glassPane.addConnectionArrow(c);
					pairTransientPanels(c);
				}
			}
		});		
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
	 * transient standard name and collectionSize
	 * 
	 * @param align
	 *            LEFT or RIGHT
	 * @param transientStandardName
	 */
	private void disableAllCheckBoxesBut(Align align, String transientStandardName,
			int collectionSize) {
		for (int i = 0; i < model.getSize(align); i++) {
			if (model.getTransientStandardName(align, i).equals(transientStandardName)
					&& model.getCollectionSize(align, i) == collectionSize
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
	private int getNumberOfTransientPanels(Align align, String transientStandardName) {
		int number = 0;
		for (int i = 0; i < model.getSize(align); i++) {
			if (model.getTransientStandardName(align, i).equals(
					transientStandardName)) {
				number++;
			}
		}
		return number;
	}

	public void repaintGlassPane() {
		glassPane.repaint();
	}
	
}
