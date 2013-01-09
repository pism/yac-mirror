package junit;

import static org.junit.Assert.*;
import gui.CouplingGui;

import org.junit.Ignore;
import org.junit.Test;

import controller.GuiController;

public class GuiControllerTest {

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
	
	@Ignore
	public void testRegisterCouplingGui() {
		GuiController controller = GuiController.getInstance();
		CouplingGui gui = new CouplingGui();
		gui.createAndShowGui();
		controller.registerCouplingGui(gui);
		fail("Not yet implemented");
	}

}
