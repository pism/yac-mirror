package de.mpg.mpimet.yacgui.controller;

import java.io.File;
import java.util.HashMap;
import java.util.Map;

import javax.swing.JPanel;

import de.mpg.mpimet.yacgui.ui.XmlFileChooser;
import de.mpg.mpimet.yacgui.ui.couple.CouplePanel;

public class CoupleSelectionController {

	/** Singleton instance of CoupleSelectionController */
	private static CoupleSelectionController instance;

	/** CoupleSelection-index : Selection */
	private Map<Integer, Selection> selections;

	/**
	 * Represents the state a couple selection is in.
	 */
	private enum SelectionState {
		EMPTY, LEFT_LOADED, RIGHT_LOADED, FULLY_LOADED
	}

	private class Selection {
		public SelectionState state;
		public CouplePanel couplePanel;
		public String leftPath;
		public String rightPath;

		public Selection() {
			state = SelectionState.EMPTY;
		}
	}

	/**
	 * Private constructor: hide from outside to prevent creation of several
	 * instances.
	 */
	private CoupleSelectionController() {
		selections = new HashMap<Integer, Selection>();
	}

	/**
	 * @return singleton instance of CoupleSelectionController
	 */
	public static CoupleSelectionController getInstance() {
		if (instance == null) {
			instance = new CoupleSelectionController();
		}
		return instance;
	}

	public void registerCouplePanel(CouplePanel couplePanel, int index) {
		Selection selection = new Selection();
		selection.couplePanel = couplePanel;
		selections.put(index, selection);
	}

	public void clearSelection(int index) {
		Selection selection = selections.get(index);
		selection.leftPath = null;
		selection.rightPath = null;
		
		selection.state = SelectionState.EMPTY;
		goToStateEmpty(selection.couplePanel);
	}

	public void loadComponent1(int index) {
		Selection selection = selections.get(index);
		selection.leftPath = chooseComponentPath(selection.couplePanel);
		selection.couplePanel.updateComponent1Title(selection.leftPath);
		
		if (selection.state == SelectionState.RIGHT_LOADED) {
			selection.state = SelectionState.FULLY_LOADED;
			goToStateFullyLoaded(selection.couplePanel);
		} else {
			selection.state = SelectionState.LEFT_LOADED;
		}
	}

	public void loadComponent2(int index) {
		Selection selection = selections.get(index);
		selection.rightPath = chooseComponentPath(selection.couplePanel);
		selection.couplePanel.updateComponent2Title(selection.rightPath);
		
		if (selection.state == SelectionState.LEFT_LOADED) {
			selection.state = SelectionState.FULLY_LOADED;
			goToStateFullyLoaded(selection.couplePanel);
		} else {
			selection.state = SelectionState.RIGHT_LOADED;
		}
	}

	public void editCoupling(int index) {
		// TODO
	}
	
	private static void goToStateFullyLoaded(CouplePanel couplePanel) {
		couplePanel.enableButtons();
	}
	
	private static void goToStateEmpty(CouplePanel couplePanel) {
		couplePanel.disableButtons();
		couplePanel.resetTitles();
	}
	
	private static String chooseComponentPath(JPanel panel) {
		File componentFile = XmlFileChooser.chooseFileOpen(panel);
		if (componentFile == null) {
			// TODO error message
			return null;
		}
		return componentFile.getPath();
	}
}
