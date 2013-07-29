package junit;

import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;

import model.Model;

import org.junit.Before;
import org.junit.Test;

import util.Align;
import util.LittleHelper;
import util.XmlDomHandler;
import xml.Component;
import xml.Grid;
import xml.Transient;
import xml.TransientGridRef;

public class ModelTest extends Model {

	private final static String COMPONENT1 = "res/xml/component1.xml";

	/** Component validating to component.xsd */
	private Component dummyComponent;

	@Before
	public void setUp() throws Exception {
		if (dummyComponent == null) {
			dummyComponent = new Component(0, "", "", "",
					new HashMap<Integer, TransientGridRef>(),
					new HashMap<Integer, Transient>(),
					new HashMap<Integer, Grid>());
		}
	}

	@Test
	public void testModel() {
		Model model = new Model();
		assertTrue("Model is null", model != null);
	}

	@Test
	public void testLoadComponent_leftFirst() {
		Component component = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component, Align.LEFT);
		assertTrue(left != null);
		assertTrue(left.component.equals(component));

		List<TransientGridRef> transientGridRefs = 
				new ArrayList<TransientGridRef>(component
						.getTransientGridRefs().values());
		transientGridRefs = LittleHelper.sortByTransientRef(transientGridRefs);
		assertTrue(left.transientGridRefs.equals(transientGridRefs));

		int id = component.getId();
		assertTrue(coupling.getComponents().containsKey(id));
		Component couplingComponent = coupling.getComponents().get(id);
		assertTrue(couplingComponent.getTransientGridRefs().equals(
				component.getTransientGridRefs()));		
		assertTrue(coupling.getTransients().equals(component.getTransients()));
		assertTrue(coupling.getGrids().equals(component.getGrids()));
	}
	
	@Test
	public void testLoadComponent_rightFirst() {
		Component component = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component, Align.RIGHT);
		assertTrue(right != null);
		assertTrue(right.component.equals(component));

		List<TransientGridRef> transientGridRefs = 
				new ArrayList<TransientGridRef>(component
						.getTransientGridRefs().values());
		transientGridRefs = LittleHelper.sortByTransientRef(transientGridRefs);
		assertTrue(right.transientGridRefs.equals(transientGridRefs));

		int id = component.getId();
		assertTrue(coupling.getComponents().containsKey(id));
		Component couplingComponent = coupling.getComponents().get(id);
		assertTrue(couplingComponent.getTransientGridRefs().equals(
				component.getTransientGridRefs()));		
		assertTrue(coupling.getTransients().equals(component.getTransients()));
		assertTrue(coupling.getGrids().equals(component.getGrids()));
	}

	@Test
	public void testLoadCoupling() {
		fail("Not yet implemented");
	}

	@Test
	public void testLoadCouplingCoupling() {
		fail("Not yet implemented");
	}

	@Test
	public void testLoadCouple() {
		fail("Not yet implemented");
	}

	@Test
	public void testResetData() {
		Model model = new Model();
		Model newModel = model;
		model.loadComponent(dummyComponent, Align.LEFT);
		model.resetData();
		assertTrue("model data is expected to be the same like new Model",
				model.equals(newModel));
	}

	@Test
	public void testGetSize() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetComponentId() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetComponentName() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetComponentModel() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetComponentSimulated() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetTransientStandardNames() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetGridNames() {
		fail("Not yet implemented");
	}

	@Test
	public void testHasSeveral() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetTransientStandardName() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetGridName() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetTransientGridRefs() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetComponentTransientGridRefs() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetTransients() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetGrids() {
		fail("Not yet implemented");
	}

	@Test
	public void testHasLastSelectedTransient() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetLastSelectedTransientPanelIndex() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetLastSelectedTransientPanelIndex() {
		fail("Not yet implemented");
	}

	@Test
	public void testResetLastSelectedTransientPanelIndex() {
		fail("Not yet implemented");
	}

	@Test
	public void testIsConnected() {
		fail("Not yet implemented");
	}

	@Test
	public void testIsSource() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetConnection() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetConnection() {
		fail("Not yet implemented");
	}

	@Test
	public void testRemoveConnection() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetCouplingDataStringStringStringListOfString() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetCouplingDataStringStringStringIntIntIntStringInt() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetCouplingDataStringStringStringDoubleStringBooleanBoolean() {
		fail("Not yet implemented");
	}
}
