package junit;

import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import model.Model;

import org.junit.Before;
import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.ExpectedException;

import util.Align;
import util.LittleHelper;
import util.XmlDomHandler;
import xml.Component;
import xml.Couple;
import xml.Coupling;
import xml.Grid;
import xml.Transient;
import xml.TransientGridRef;

public class ModelTest extends Model {

	private final static String COMPONENT1 = "res/xml/component1.xml";
	private final static String COMPONENT2 = "res/xml/component2.xml";
	private final static String COUPLING = "res/xml/coupling.xml";

	/** Component validating to component.xsd */
	private Component dummyComponent;

	@Rule
	public ExpectedException thrown = ExpectedException.none();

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

		List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
				component.getTransientGridRefs().values());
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

		List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
				component.getTransientGridRefs().values());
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
	public void testLoadComponent_leftOverwrite() {
		// load a component
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, Align.LEFT);

		// overwrite with different component
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		loadComponent(component2, Align.LEFT);

		assertTrue(left != null);
		assertTrue(left.component.equals(component2));

		List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
				component2.getTransientGridRefs().values());
		transientGridRefs = LittleHelper.sortByTransientRef(transientGridRefs);
		assertTrue(left.transientGridRefs.equals(transientGridRefs));

		int id = component2.getId();
		assertTrue(coupling.getComponents().containsKey(id));
		Component couplingComponent = coupling.getComponents().get(id);
		assertTrue(couplingComponent.getTransientGridRefs().equals(
				component2.getTransientGridRefs()));
		assertTrue(coupling.getTransients().equals(component2.getTransients()));
		assertTrue(coupling.getGrids().equals(component2.getGrids()));
	}

	@Test
	public void testLoadComponent_rightOverwrite() {
		// load a component
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, Align.RIGHT);

		// overwrite with different component
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		loadComponent(component2, Align.RIGHT);

		assertTrue(right != null);
		assertTrue(right.component.equals(component2));

		List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
				component2.getTransientGridRefs().values());
		transientGridRefs = LittleHelper.sortByTransientRef(transientGridRefs);
		assertTrue(right.transientGridRefs.equals(transientGridRefs));

		int id = component2.getId();
		assertTrue(coupling.getComponents().containsKey(id));
		Component couplingComponent = coupling.getComponents().get(id);
		assertTrue(couplingComponent.getTransientGridRefs().equals(
				component2.getTransientGridRefs()));
		assertTrue(coupling.getTransients().equals(component2.getTransients()));
		assertTrue(coupling.getGrids().equals(component2.getGrids()));
	}

	@Test
	public void testLoadComponent_leftSecond() {
		// load right component first
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		loadComponent(component2, Align.RIGHT);

		// then load left component
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, Align.LEFT);

		assertTrue(left != null);
		assertTrue(right != null);
		assertTrue(right.component.equals(component2));
		assertTrue(left.component.equals(component1));

		List<TransientGridRef> transientGridRefs2 = new ArrayList<TransientGridRef>(
				component2.getTransientGridRefs().values());
		transientGridRefs2 = LittleHelper
				.sortByTransientRef(transientGridRefs2);
		assertTrue(right.transientGridRefs.equals(transientGridRefs2));
		List<TransientGridRef> transientGridRefs1 = new ArrayList<TransientGridRef>(
				component1.getTransientGridRefs().values());
		transientGridRefs1 = LittleHelper
				.sortByTransientRef(transientGridRefs1);
		assertTrue(left.transientGridRefs.equals(transientGridRefs1));

		int idRight = component2.getId();
		int idLeft = component1.getId();
		assertTrue(coupling.getComponents().containsKey(idRight));
		assertTrue(coupling.getComponents().containsKey(idLeft));

		Component couplingComponentRight = coupling.getComponents()
				.get(idRight);
		Component couplingComponentLeft = coupling.getComponents().get(idLeft);
		assertTrue(couplingComponentRight.getTransientGridRefs().equals(
				component2.getTransientGridRefs()));
		assertTrue(couplingComponentLeft.getTransientGridRefs().equals(
				component1.getTransientGridRefs()));

		List<String> transientsRight = LittleHelper
				.getTransientStandardNames(component2.getTransients());
		List<String> transientsLeft = LittleHelper
				.getTransientStandardNames(component1.getTransients());
		assertTrue(LittleHelper.transientsContainAll(coupling.getTransients(),
				transientsRight));
		assertTrue(LittleHelper.transientsContainAll(coupling.getTransients(),
				transientsLeft));

		List<String> gridsRight = LittleHelper.getAliasNames(component2
				.getGrids());
		List<String> gridsLeft = LittleHelper.getAliasNames(component1
				.getGrids());
		assertTrue(LittleHelper
				.gridsContainAll(coupling.getGrids(), gridsRight));
		assertTrue(LittleHelper.gridsContainAll(coupling.getGrids(), gridsLeft));
	}

	@Test
	public void testLoadComponent_rightSecond() {
		// load left component first
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, Align.LEFT);

		// then load right component
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		loadComponent(component2, Align.RIGHT);

		assertTrue(left != null);
		assertTrue(right != null);
		assertTrue(right.component.equals(component2));
		assertTrue(left.component.equals(component1));

		List<TransientGridRef> transientGridRefs2 = new ArrayList<TransientGridRef>(
				component2.getTransientGridRefs().values());
		transientGridRefs2 = LittleHelper
				.sortByTransientRef(transientGridRefs2);
		assertTrue(right.transientGridRefs.equals(transientGridRefs2));
		List<TransientGridRef> transientGridRefs1 = new ArrayList<TransientGridRef>(
				component1.getTransientGridRefs().values());
		transientGridRefs1 = LittleHelper
				.sortByTransientRef(transientGridRefs1);
		assertTrue(left.transientGridRefs.equals(transientGridRefs1));

		int idRight = component2.getId();
		int idLeft = component1.getId();
		assertTrue(coupling.getComponents().containsKey(idRight));
		assertTrue(coupling.getComponents().containsKey(idLeft));

		Component couplingComponentRight = coupling.getComponents()
				.get(idRight);
		Component couplingComponentLeft = coupling.getComponents().get(idLeft);
		assertTrue(couplingComponentRight.getTransientGridRefs().equals(
				component2.getTransientGridRefs()));
		assertTrue(couplingComponentLeft.getTransientGridRefs().equals(
				component1.getTransientGridRefs()));

		List<String> transientsRight = LittleHelper
				.getTransientStandardNames(component2.getTransients());
		List<String> transientsLeft = LittleHelper
				.getTransientStandardNames(component1.getTransients());
		assertTrue(LittleHelper.transientsContainAll(coupling.getTransients(),
				transientsRight));
		assertTrue(LittleHelper.transientsContainAll(coupling.getTransients(),
				transientsLeft));

		List<String> gridsRight = LittleHelper.getAliasNames(component2
				.getGrids());
		List<String> gridsLeft = LittleHelper.getAliasNames(component1
				.getGrids());
		assertTrue(LittleHelper
				.gridsContainAll(coupling.getGrids(), gridsRight));
		assertTrue(LittleHelper.gridsContainAll(coupling.getGrids(), gridsLeft));
	}
	
	@Test
	public void testLoadComponentComponent() {
		// read component from XML and load it
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1);
		
		// GUI values should be empty
		assertTrue(left.component == null);
		assertTrue(right.component == null);
		assertTrue(connections.isEmpty());
		assertTrue(activeCoupleId == null);
		
		// Coupling should have values
		assertTrue(coupling.getComponents().containsKey(component1.getId()));
		List<String> transientStandardNames = LittleHelper
				.getTransientStandardNames(component1.getTransients());
		assertTrue(LittleHelper.transientsContainAll(coupling.getTransients(), 
				transientStandardNames));
		List<String> aliasNames = LittleHelper.getAliasNames(
				component1.getGrids());
		assertTrue(LittleHelper.gridsContainAll(coupling.getGrids(), 
				aliasNames));
	}

	@Test
	public void testLoadCoupling() {
		// precondition: components are loaded
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		loadComponent(component1, Align.LEFT);
		loadComponent(component2, Align.RIGHT);

		// load coupling
		loadCoupling();

		// tests
		String coupleId = String.valueOf(component1.getId()) + "-"
				+ String.valueOf(component2.getId());
		assertTrue(coupling.getCouples().containsKey(coupleId));
		assertTrue(coupling.getCouples().get(coupleId).getTransientCouples()
				.isEmpty());
		assertTrue(activeCoupleId.equals(coupleId));
	}

	@Test
	public void testLoadCouplingException_notLoaded() throws Error {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Not both components are loaded");

		loadCoupling();
	}

	@Test
	public void testLoadCouplingException_onlyLeftLoaded() throws Error {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Not both components are loaded");

		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, Align.LEFT);
		loadCoupling();
	}

	@Test
	public void testLoadCouplingException_onlyRightLoaded() throws Error {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Not both components are loaded");

		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, Align.RIGHT);
		loadCoupling();
	}

	@Test
	public void testLoadCouplingCoupling_EmptyCoupling() {
		// load empty coupling
		// typical usage: components, transients, grids, transientGridRefs are
		// given
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		Coupling coupling = new Coupling();
		coupling.addComponent(component1);
		coupling.addComponent(component2);
		loadCoupling(coupling);

		// test
		assertTrue(this.coupling.equals(coupling));
		assertTrue(left != null);
		assertTrue(right != null);
		assertTrue(left.component != null);
		assertTrue(right.component != null);
		assertTrue(activeCoupleId.equals(component1.getId() + "-"
				+ component2.getId()));
	}

	@Test
	public void testLoadCouplingCoupling_fromFile() {
		// load coupling from file
		Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
		loadCoupling(coupling);

		// test
		assertTrue(this.coupling.equals(coupling));
		assertTrue(left != null);
		assertTrue(right != null);
		assertTrue(left.component != null);
		assertTrue(right.component != null);
		assertTrue(activeCoupleId != null);
	}

	@Test
	public void testLoadCouplingCoupling_overwrite() {
		// load coupling from file
		Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
		loadCoupling(coupling);

		// load empty coupling
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		Coupling couplingNew = new Coupling();
		couplingNew.addComponent(component1);
		couplingNew.addComponent(component2);
		loadCoupling(couplingNew);

		// test
		assertTrue(activeCoupleId.equals(component1.getId() + "-"
				+ component2.getId()));
	}

	@Test
	public void testLoadCouplingCouplingException_noComponents() {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Coupling is incomplete");

		// incomplete coupling: no components loaded
		Coupling coupling = new Coupling();
		loadCoupling(coupling);
	}

	@Test
	public void testLoadCouplingCouplingException_onlyOneComponent() {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Coupling is incomplete");

		// incomplete coupling: only one component loaded
		Coupling coupling = new Coupling();
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		coupling.addComponent(component1);
		loadCoupling(coupling);
	}

	@Test
	public void testLoadCouple() {
		// load components
		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		Component component2 = new XmlDomHandler(COMPONENT2).buildComponent();
		loadComponent(component1);
		loadComponent(component2);
		
		// load couple
		Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
		Couple couple = new ArrayList<Couple>(coupling.getCouples().values())
				.get(0);
		loadCouple(couple);
		
		// tests
		assertTrue(coupling.getCouples().size() == 1);
		assertTrue(left.component.getId() == couple.getComponent1Id());
		assertTrue(right.component.getId() == couple.getComponent2Id());
		assertFalse(connections.isEmpty());
	}
	
	@Test
	public void testLoadCouple_detailed() {
		// load couple
		Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
		loadCoupling(coupling);	// calls loadCouple();
		
		// tests: assume values from xml file
		assertTrue(left.component.getId() == 1);
		assertTrue(right.component.getId() == 2);
		assertTrue(connections.size() == 2);
		assertTrue(connections.connectionExists(Align.LEFT, 0));
		assertTrue(connections.connectionExists(Align.RIGHT, 2));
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
