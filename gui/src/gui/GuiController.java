package gui;

import java.io.File;

import util.Align;
import util.XmlDomHandler;
import xml.Component;
import xml.Coupling;

/**
 * GuiController holds the Coupling model and acts as central controller that 
 * manipulates the GUI according to the model state and vice versa.
 * 
 * <br>
 * This class is a singleton, that is there will only be 1 instance of it. It 
 * can be accessed via the static method {@link #getInstance()}.
 */
public class GuiController {
	
	/** Singleton instance of GuiController */
	private static GuiController instance;
	
	private Coupling couplingModel;
	private Component componentLeft;
	private Component componentRight;
	private GuiState state;
	
	/**
	 * Represents the state the GUI is in.<br>
	 * The GUI will only have its full functionality if it's fully loaded.
	 */
	private enum GuiState {
		EMPTY, LEFT_LOADED, RIGHT_LOADED, FULLY_LOADED
	}
	
	/**
	 * Private constructor: hide from outside to prevent creation of several
	 * instances.
	 */
	private GuiController() {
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
	
	// Methods for updating the data models
	
	public void loadComponentIntoComponentPanel(File componentXmlFile, 
			ComponentPanel target, Align align) {
		XmlDomHandler handler = new XmlDomHandler(componentXmlFile.getPath());
		if (align.isLeft()) {
			componentLeft = handler.buildComponent();
		} else {
			componentRight = handler.buildComponent();
		}
		switch (state) {
		case EMPTY:
			state = align.isLeft() ? GuiState.LEFT_LOADED
					: GuiState.RIGHT_LOADED;
			break;
		case LEFT_LOADED:
			if (align.isRight()) {
				// TODO load GUI
				state = GuiState.FULLY_LOADED;
			}
			break;
		case RIGHT_LOADED:
			if (align.isLeft()) {
				// TODO load GUI
				state = GuiState.FULLY_LOADED;
			}
			break;
		case FULLY_LOADED:
			state = align.isLeft() ? GuiState.LEFT_LOADED
					: GuiState.RIGHT_LOADED;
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
	public void updateCoupling(Component component1, Component component2) {
		couplingModel = new Coupling(component1, component2);
	}
	
	// Methods for passing information to the GUI panels

	public Component getComponentModel(Align align) {
		return align.isLeft() ? componentLeft : componentRight;
	}

}
