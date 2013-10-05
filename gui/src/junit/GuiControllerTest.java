package junit;

import static org.junit.Assert.*;

import java.io.File;

import gui.CouplingGui;

import org.junit.Ignore;
import org.junit.Test;

import util.Align;

import controller.GuiController;

/**
 * JUnit tests for {@link GuiController}.
 * 
 * <p>
 * Some of the tests below will be ignored, because they require user input. To 
 * test them anyway, comment out the line saying '@Ignore'. In the test then a 
 * Dialog is displayed. Click the button as the instruction of the '@Ignore' 
 * line says.
 * 
 * @author teresa
 *
 */
public class GuiControllerTest extends GuiController {
	
	private final static String FILE_COMPONENT1 = "res/xml/component1.xml";
	private final static String FILE_COMPONENT2 = "res/xml/component2.xml";
	private final static String FILE_COUPLING = "res/xml/coupling.xml";

	// creation and initialization
	
	@Test
	public void testGetInstance() {
		GuiController controller = GuiController.getInstance();
		GuiController controllerCopy = GuiController.getInstance();
		assertTrue(controller != null);
		assertTrue(controllerCopy != null);
		assertTrue(controller.equals(controllerCopy));
		assertTrue(controller == controllerCopy);
		
		CouplingGui gui = new CouplingGui();
		gui.createAndShowGui();
		controller.registerCouplingGui(gui);
		GuiController otherCopy = GuiController.getInstance();
		assertTrue(controller.equals(otherCopy));
		assertTrue(controller == otherCopy);
		assertTrue(controllerCopy.equals(controller));
		assertTrue(controllerCopy == controller);
	}
	
	@Test
	public void testRegisterCouplingGui() {
		CouplingGui gui = new CouplingGui();
		gui.createAndShowGui();
		registerCouplingGui(gui);
		assertEquals(this.gui, gui);
	}

	// finite state machine
	
	@Test
	public void testState_stateEmpty() {
		createShowRegisterGui();
		assertSame(state, GuiState.EMPTY);
	}
	
	@Test
	public void testState_stateLeftLoaded() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		assertSame(state, GuiState.LEFT_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Yes'")
	public void testState_stateLeftLoaded_overwrite() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		assertSame(state, GuiState.LEFT_LOADED);
	}
	
	@Test
	public void testState_stateRightLoaded() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		assertSame(state, GuiState.RIGHT_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Yes'")
	public void testState_stateRightLoaded_overwrite() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		assertSame(state, GuiState.RIGHT_LOADED);
	}
	
	@Test
	public void testState_stateFullyLoaded() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_overwrite() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		openCoupling(new File(FILE_COUPLING));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_overwriteLeft() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_overwriteRight() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	public void testState_stateFullyLoaded_LeftRight() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_LeftRight_overwrite() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		openCoupling(new File(FILE_COUPLING));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_LeftRight_overwriteLeft() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_LeftRight_overwriteRight() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	public void testState_stateFullyLoaded_RightLeft() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_RightLeft_overwrite() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		openCoupling(new File(FILE_COUPLING));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_RightLeft_overwriteLeft() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testState_stateFullyLoaded_RightLeft_overwriteRight() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		assertSame(state, GuiState.FULLY_LOADED);
	}
	
	// GUI
	
	@Test
	public void testGui_stateEmpty() {
		createShowRegisterGui();
		assertTrue(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.RIGHT).isEmpty());
	}
	
	@Test
	public void testGui_openComponentLeft() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreDisabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT).isEmpty());
	}
	
	@Test
	@Ignore("User input required: click 'Yes'")
	public void testGui_openComponentLeft_overwrite() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreDisabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT).isEmpty());
	}
	
	@Test
	public void testGui_openComponentRight() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreDisabled());
		assertTrue(gui.getComponentPanel(Align.LEFT).isEmpty());
	}
	
	@Test
	@Ignore("User input required: click 'Yes'")
	public void testGui_openComponentRight_overwrite() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreDisabled());
		assertTrue(gui.getComponentPanel(Align.LEFT).isEmpty());
	}
	
	@Test
	public void testGui_openComponent() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponent_overwrite() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		openCoupling(new File(FILE_COUPLING));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponent_overwriteLeft() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponent_overwriteRight() {
		createShowRegisterGui();
		openCoupling(new File(FILE_COUPLING));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	public void testGui_openComponentLeftRight() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponentLeftRight_overwrite() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		openCoupling(new File(FILE_COUPLING));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponentLeftRight_overwriteLeft() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponentLeftRight_overwriteRight() {
		createShowRegisterGui();
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	public void testGui_openComponentRightLeft() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));		
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponentRightLeft_overwrite() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));		
		openCoupling(new File(FILE_COUPLING));
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponentRightLeft_overwriteLeft() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));		
		openComponent(Align.LEFT, new File(FILE_COMPONENT1));		
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	@Test
	@Ignore("User input required: click 'Overwrite without saving'")
	public void testGui_openComponentRightLeft_overwriteRight() {
		createShowRegisterGui();
		openComponent(Align.RIGHT, new File(FILE_COMPONENT1));
		openComponent(Align.LEFT, new File(FILE_COMPONENT2));		
		openComponent(Align.RIGHT, new File(FILE_COMPONENT2));		
		assertFalse(gui.getComponentPanel(Align.LEFT).isEmpty());
		assertFalse(gui.getComponentPanel(Align.RIGHT).isEmpty());
		assertTrue(gui.getComponentPanel(Align.LEFT)
				.allCheckBoxesAreEnabled());
		assertTrue(gui.getComponentPanel(Align.RIGHT)
				.allCheckBoxesAreEnabled());
	}
	
	// helper methods
	
	private void createShowRegisterGui() {
		CouplingGui gui = new CouplingGui();
		gui.createAndShowGui();
		registerCouplingGui(gui);
	}
}
