package de.mpg.mpimet.yacgui.junit;

import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import org.junit.Before;
import org.junit.Ignore;
import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.ExpectedException;

import de.mpg.mpimet.yacgui.model.Model;
import de.mpg.mpimet.yacgui.utils.Align;
import de.mpg.mpimet.yacgui.utils.Helper;
import de.mpg.mpimet.yacgui.utils.XmlDomHandler;
import de.mpg.mpimet.yacgui.utils.XmlDomHandlerException;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;
import de.mpg.mpimet.yacgui.xml.Coupling;
import de.mpg.mpimet.yacgui.xml.Grid;
import de.mpg.mpimet.yacgui.xml.Transient;
import de.mpg.mpimet.yacgui.xml.TransientGridRef;

public class ModelTest extends Model {

	private final static String COMPONENT1 = "res/xml/component1.xml";
	private final static String COMPONENT2 = "res/xml/component2.xml";
	private final static String COUPLING = "res/xml/coupling.xml";
	private final static Align LEFT = Align.LEFT;
	private final static Align RIGHT = Align.RIGHT;

	// values to be expected
	List<TransientGridRef> transientGridRefLeft = Arrays.asList(
			new TransientGridRef(1, 1, 1, 2), new TransientGridRef(2, 1, 2, 2),
			new TransientGridRef(3, 3, 3, 2), new TransientGridRef(4, 4, 4, 2),
			new TransientGridRef(5, 5, 5, 2));
	List<TransientGridRef> transientGridRefRight = Arrays.asList(
			new TransientGridRef(1, 1, 2, 2), new TransientGridRef(2, 2, 2, 2),
			new TransientGridRef(3, 3, 2, 2), new TransientGridRef(4, 4, 6, 2),
			new TransientGridRef(5, 5, 6, 2));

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
		try {
			Component component = new XmlDomHandler(COMPONENT1)
					.buildComponent();

			loadComponent(component, LEFT);
			assertTrue(left != null);
			assertTrue(left.component.equals(component));

			List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
					component.getTransientGridRefs().values());
			transientGridRefs = Helper
					.sortByTransientRef(transientGridRefs);
			assertTrue(left.transientGridRefs.equals(transientGridRefs));

			int id = component.getId();
			assertTrue(coupling.getComponents().containsKey(id));
			Component couplingComponent = coupling.getComponents().get(id);
			assertTrue(couplingComponent.getTransientGridRefs().equals(
					component.getTransientGridRefs()));
			assertTrue(coupling.getTransients().equals(
					component.getTransients()));
			assertTrue(coupling.getGrids().equals(component.getGrids()));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadComponent_rightFirst() {
		try {
			Component component = new XmlDomHandler(COMPONENT1)
					.buildComponent();

			loadComponent(component, RIGHT);
			assertTrue(right != null);
			assertTrue(right.component.equals(component));

			List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
					component.getTransientGridRefs().values());
			transientGridRefs = Helper
					.sortByTransientRef(transientGridRefs);
			assertTrue(right.transientGridRefs.equals(transientGridRefs));

			int id = component.getId();
			assertTrue(coupling.getComponents().containsKey(id));
			Component couplingComponent = coupling.getComponents().get(id);
			assertTrue(couplingComponent.getTransientGridRefs().equals(
					component.getTransientGridRefs()));
			assertTrue(coupling.getTransients().equals(
					component.getTransients()));
			assertTrue(coupling.getGrids().equals(component.getGrids()));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadComponent_leftOverwrite() {
		try {
			// load a component
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();

			loadComponent(component1, LEFT);

			// overwrite with different component
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
			loadComponent(component2, LEFT);

			assertTrue(left != null);
			assertTrue(left.component.equals(component2));

			List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
					component2.getTransientGridRefs().values());
			transientGridRefs = Helper
					.sortByTransientRef(transientGridRefs);
			assertTrue(left.transientGridRefs.equals(transientGridRefs));

			int id = component2.getId();
			assertTrue(coupling.getComponents().containsKey(id));
			Component couplingComponent = coupling.getComponents().get(id);
			assertTrue(couplingComponent.getTransientGridRefs().equals(
					component2.getTransientGridRefs()));
			assertTrue(coupling.getTransients().equals(
					component2.getTransients()));
			assertTrue(coupling.getGrids().equals(component2.getGrids()));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadComponent_rightOverwrite() {
		try {
			// load a component
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			loadComponent(component1, RIGHT);

			// overwrite with different component
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
			loadComponent(component2, RIGHT);

			assertTrue(right != null);
			assertTrue(right.component.equals(component2));

			List<TransientGridRef> transientGridRefs = new ArrayList<TransientGridRef>(
					component2.getTransientGridRefs().values());
			transientGridRefs = Helper
					.sortByTransientRef(transientGridRefs);
			assertTrue(right.transientGridRefs.equals(transientGridRefs));

			int id = component2.getId();
			assertTrue(coupling.getComponents().containsKey(id));
			Component couplingComponent = coupling.getComponents().get(id);
			assertTrue(couplingComponent.getTransientGridRefs().equals(
					component2.getTransientGridRefs()));
			assertTrue(coupling.getTransients().equals(
					component2.getTransients()));
			assertTrue(coupling.getGrids().equals(component2.getGrids()));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadComponent_leftSecond() {
		try {
			// load right component first
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
			loadComponent(component2, RIGHT);

			// then load left component
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			loadComponent(component1, LEFT);

			assertTrue(left != null);
			assertTrue(right != null);
			assertTrue(right.component.equals(component2));
			assertTrue(left.component.equals(component1));

			List<TransientGridRef> transientGridRefs2 = new ArrayList<TransientGridRef>(
					component2.getTransientGridRefs().values());
			transientGridRefs2 = Helper
					.sortByTransientRef(transientGridRefs2);
			assertTrue(right.transientGridRefs.equals(transientGridRefs2));
			List<TransientGridRef> transientGridRefs1 = new ArrayList<TransientGridRef>(
					component1.getTransientGridRefs().values());
			transientGridRefs1 = Helper
					.sortByTransientRef(transientGridRefs1);
			assertTrue(left.transientGridRefs.equals(transientGridRefs1));

			int idRight = component2.getId();
			int idLeft = component1.getId();
			assertTrue(coupling.getComponents().containsKey(idRight));
			assertTrue(coupling.getComponents().containsKey(idLeft));

			Component couplingComponentRight = coupling.getComponents().get(
					idRight);
			Component couplingComponentLeft = coupling.getComponents().get(
					idLeft);
			assertTrue(couplingComponentRight.getTransientGridRefs().equals(
					component2.getTransientGridRefs()));
			assertTrue(couplingComponentLeft.getTransientGridRefs().equals(
					component1.getTransientGridRefs()));

			List<String> transientsRight = Helper
					.getTransientStandardNames(component2.getTransients());
			List<String> transientsLeft = Helper
					.getTransientStandardNames(component1.getTransients());
			assertTrue(Helper.transientsContainAll(
					coupling.getTransients(), transientsRight));
			assertTrue(Helper.transientsContainAll(
					coupling.getTransients(), transientsLeft));

			List<String> gridsRight = Helper.getAliasNames(component2
					.getGrids());
			List<String> gridsLeft = Helper.getAliasNames(component1
					.getGrids());
			assertTrue(Helper.gridsContainAll(coupling.getGrids(),
					gridsRight));
			assertTrue(Helper.gridsContainAll(coupling.getGrids(),
					gridsLeft));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadComponent_rightSecond() {
		try {
			// load left component first
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			loadComponent(component1, LEFT);

			// then load right component
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
			loadComponent(component2, RIGHT);

			assertTrue(left != null);
			assertTrue(right != null);
			assertTrue(right.component.equals(component2));
			assertTrue(left.component.equals(component1));

			List<TransientGridRef> transientGridRefs2 = new ArrayList<TransientGridRef>(
					component2.getTransientGridRefs().values());
			transientGridRefs2 = Helper
					.sortByTransientRef(transientGridRefs2);
			assertTrue(right.transientGridRefs.equals(transientGridRefs2));
			List<TransientGridRef> transientGridRefs1 = new ArrayList<TransientGridRef>(
					component1.getTransientGridRefs().values());
			transientGridRefs1 = Helper
					.sortByTransientRef(transientGridRefs1);
			assertTrue(left.transientGridRefs.equals(transientGridRefs1));

			int idRight = component2.getId();
			int idLeft = component1.getId();
			assertTrue(coupling.getComponents().containsKey(idRight));
			assertTrue(coupling.getComponents().containsKey(idLeft));

			Component couplingComponentRight = coupling.getComponents().get(
					idRight);
			Component couplingComponentLeft = coupling.getComponents().get(
					idLeft);
			assertTrue(couplingComponentRight.getTransientGridRefs().equals(
					component2.getTransientGridRefs()));
			assertTrue(couplingComponentLeft.getTransientGridRefs().equals(
					component1.getTransientGridRefs()));

			List<String> transientsRight = Helper
					.getTransientStandardNames(component2.getTransients());
			List<String> transientsLeft = Helper
					.getTransientStandardNames(component1.getTransients());
			assertTrue(Helper.transientsContainAll(
					coupling.getTransients(), transientsRight));
			assertTrue(Helper.transientsContainAll(
					coupling.getTransients(), transientsLeft));

			List<String> gridsRight = Helper.getAliasNames(component2
					.getGrids());
			List<String> gridsLeft = Helper.getAliasNames(component1
					.getGrids());
			assertTrue(Helper.gridsContainAll(coupling.getGrids(),
					gridsRight));
			assertTrue(Helper.gridsContainAll(coupling.getGrids(),
					gridsLeft));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadComponentComponent() {
		try {
			// read component from XML and load it
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			loadComponent(component1);

			// GUI values should be empty
			assertTrue(left.component == null);
			assertTrue(right.component == null);
			assertTrue(connections.isEmpty());
			assertTrue(activeCoupleId == null);

			// Coupling should have values
			assertTrue(coupling.getComponents().containsKey(component1.getId()));
			List<String> transientStandardNames = Helper
					.getTransientStandardNames(component1.getTransients());
			assertTrue(Helper.transientsContainAll(
					coupling.getTransients(), transientStandardNames));
			List<String> aliasNames = Helper.getAliasNames(component1
					.getGrids());
			assertTrue(Helper.gridsContainAll(coupling.getGrids(),
					aliasNames));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadCoupling() {
		try {
			// precondition: components are loaded
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
			loadComponent(component1, LEFT);
			loadComponent(component2, RIGHT);

			// load coupling
			loadNewCouple();

			// tests
			String coupleId = String.valueOf(component1.getId()) + "-"
					+ String.valueOf(component2.getId());
			assertTrue(coupling.getCouples().containsKey(coupleId));
			assertTrue(coupling.getCouples().get(coupleId)
					.getTransientCouples().isEmpty());
			assertTrue(activeCoupleId.equals(coupleId));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadCouplingException_notLoaded() throws Error {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Not both components are loaded");

		loadNewCouple();
	}

	@Test
	public void testLoadCouplingException_onlyLeftLoaded()
			throws Error, XmlDomHandlerException {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Not both components are loaded");

		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, LEFT);
		loadNewCouple();
	}

	@Test
	public void testLoadCouplingException_onlyRightLoaded()
			throws Error, XmlDomHandlerException {
		// specify expected exception
		thrown.expect(Error.class);
		thrown.expectMessage("Not both components are loaded");

		Component component1 = new XmlDomHandler(COMPONENT1).buildComponent();
		loadComponent(component1, RIGHT);
		loadNewCouple();
	}

	@Test
	public void testLoadCouplingCoupling_EmptyCoupling() {
		try {
			// load empty coupling
			// typical usage: components, transients, grids, transientGridRefs
			// are
			// given
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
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
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadCouplingCoupling_fromFile() {
		try {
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
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadCouplingCoupling_overwrite() {
		try {
			// load coupling from file
			Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
			loadCoupling(coupling);

			// load empty coupling
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
			Coupling couplingNew = new Coupling();
			couplingNew.addComponent(component1);
			couplingNew.addComponent(component2);
			loadCoupling(couplingNew);

			// test
			assertTrue(activeCoupleId.equals(component1.getId() + "-"
					+ component2.getId()));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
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
	public void testLoadCouplingCouplingException_onlyOneComponent()
			throws XmlDomHandlerException {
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
		try {
			// load components
			Component component1 = new XmlDomHandler(COMPONENT1)
					.buildComponent();
			Component component2 = new XmlDomHandler(COMPONENT2)
					.buildComponent();
			loadComponent(component1);
			loadComponent(component2);

			// load couple
			Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
			Couple couple = new ArrayList<Couple>(coupling.getCouples()
					.values()).get(0);
			loadCouple(couple);

			// tests
			assertTrue(coupling.getCouples().size() == 1);
			assertTrue(left.component.getId() == couple.getComponent1Id());
			assertTrue(right.component.getId() == couple.getComponent2Id());
			assertFalse(connections.isEmpty());
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testLoadCouple_detailed() {
		try {
			// load couple
			Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
			loadCoupling(coupling); // calls loadCouple();

			// tests: assume values from xml file
			assertTrue(left.component.getId() == 1);
			assertTrue(right.component.getId() == 2);
			assertTrue(connections.size() == 2);
			assertTrue(connections.hasConnectionAt(LEFT, 0));
			assertTrue(connections.hasConnectionAt(RIGHT, 2));
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Test
	public void testResetData() {
		Model model = new Model();
		Model newModel = model;
		model.loadComponent(dummyComponent, LEFT);
		model.resetData();
		assertTrue("model data is expected to be the same like new Model",
				model.equals(newModel));
	}

	@Test
	public void testGetSize() {
		loadCouplingXml();
		assertTrue(getSize(LEFT) == 5);
		assertTrue(getSize(RIGHT) == 5);
	}

	@Test
	public void testGetComponentId() {
		loadCouplingXml();
		assertTrue(getComponentId(LEFT) == 1);
		assertTrue(getComponentId(RIGHT) == 2);
	}

	@Test
	public void testGetComponentName() {
		loadCouplingXml();
		assertTrue(getComponentName(LEFT).equals("ICON-ocean"));
		assertTrue(getComponentName(RIGHT).equals("ICON-atmosphere"));
	}

	@Test
	public void testGetComponentModel() {
		loadCouplingXml();
		assertTrue(getComponentModel(LEFT).equals("some_model..."));
		assertTrue(getComponentModel(RIGHT).equals("..."));
	}

	@Test
	public void testGetComponentSimulated() {
		loadCouplingXml();
		assertTrue(getComponentSimulated(LEFT).equals("ocean"));
		assertTrue(getComponentSimulated(RIGHT).equals("atmosphere"));
	}

	@Test
	public void testGetTransientStandardNames() {
		loadCouplingXml();
		List<String> transientStandardNamesLeft = 
				getTransientStandardNames(LEFT);
		List<String> transientStandardNamesRight = 
				getTransientStandardNames(RIGHT);
		assertTrue(transientStandardNamesLeft.size() == 5);
		assertTrue(transientStandardNamesRight.size() == 5);
		assertTrue(transientStandardNamesLeft.equals(Arrays.asList(
				"sea_surface_temperature", "sea_surface_temperature",
				"water_flux_into_sea_water", "grid_eastward_wind",
				"grid_northward_wind")));
		assertTrue(transientStandardNamesRight.equals(Arrays.asList(
				"sea_surface_temperature", "wind_speed",
				"water_flux_into_sea_water", "grid_eastward_wind",
				"grid_northward_wind")));
	}

	@Test
	public void testGetGridNames() {
		loadCouplingXml();
		List<String> gridNamesLeft = getGridNames(LEFT);
		List<String> gridNamesRight = getGridNames(RIGHT);
		assertTrue(gridNamesLeft.size() == 5);
		assertTrue(gridNamesRight.size() == 5);
		assertTrue(gridNamesLeft.equals(Arrays.asList("grid1", "grid2",
				"grid3", "grid4", "grid5")));
		assertTrue(gridNamesRight.equals(Arrays.asList("grid2", "grid2",
				"grid2", "grid6", "grid6")));
	}

	@Test
	public void testHasSeveral() {
		loadCouplingXml();
		assertTrue(hasSeveral(LEFT, 0));
		assertTrue(hasSeveral(LEFT, 1));
		assertFalse(hasSeveral(LEFT, 2));
		assertFalse(hasSeveral(LEFT, 3));
		assertFalse(hasSeveral(LEFT, 4));
		assertFalse(hasSeveral(RIGHT, 0));
		assertFalse(hasSeveral(RIGHT, 1));
		assertFalse(hasSeveral(RIGHT, 2));
		assertFalse(hasSeveral(RIGHT, 3));
		assertFalse(hasSeveral(RIGHT, 4));
	}

	@Test
	public void testHasSeveralException() {
		thrown.expect(IndexOutOfBoundsException.class);
		thrown.expectMessage("transientGridRefs of left only has 5 elements");
		loadCouplingXml();
		hasSeveral(LEFT, 5);
		thrown.expectMessage("transientGridRefs of right only has 5 elements");
		hasSeveral(RIGHT, 5);
	}

	@Test
	public void testGetTransientStandardName() {
		loadCouplingXml();
		assertTrue(getTransientStandardName(LEFT, 0).equals(
				"sea_surface_temperature"));
		assertTrue(getTransientStandardName(LEFT, 1).equals(
				"sea_surface_temperature"));
		assertTrue(getTransientStandardName(LEFT, 2).equals(
				"water_flux_into_sea_water"));
		assertTrue(getTransientStandardName(LEFT, 3).equals(
				"grid_eastward_wind"));
		assertTrue(getTransientStandardName(LEFT, 4).equals(
				"grid_northward_wind"));
		assertTrue(getTransientStandardName(RIGHT, 0).equals(
				"sea_surface_temperature"));
		assertTrue(getTransientStandardName(RIGHT, 1).equals("wind_speed"));
		assertTrue(getTransientStandardName(RIGHT, 2).equals(
				"water_flux_into_sea_water"));
		assertTrue(getTransientStandardName(RIGHT, 3).equals(
				"grid_eastward_wind"));
		assertTrue(getTransientStandardName(RIGHT, 4).equals(
				"grid_northward_wind"));
	}

	@Test
	public void testGetTransientStandardNameException() {
		thrown.expect(IndexOutOfBoundsException.class);
		thrown.expectMessage("transientGridRefs of left only has 5 elements");
		loadCouplingXml();
		getTransientStandardName(LEFT, 5);
		thrown.expectMessage("transientGridRefs of right only has 5 elements");
		getTransientStandardName(RIGHT, 5);
	}

	@Test
	public void testGetGridName() {
		loadCouplingXml();
		assertTrue(getGridName(LEFT, 0).equals("grid1"));
		assertTrue(getGridName(LEFT, 1).equals("grid2"));
		assertTrue(getGridName(LEFT, 2).equals("grid3"));
		assertTrue(getGridName(LEFT, 3).equals("grid4"));
		assertTrue(getGridName(LEFT, 4).equals("grid5"));
		assertTrue(getGridName(RIGHT, 0).equals("grid2"));
		assertTrue(getGridName(RIGHT, 1).equals("grid2"));
		assertTrue(getGridName(RIGHT, 2).equals("grid2"));
		assertTrue(getGridName(RIGHT, 3).equals("grid6"));
		assertTrue(getGridName(RIGHT, 4).equals("grid6"));
	}

	@Test
	public void testGetGridNameException() {
		thrown.expect(IndexOutOfBoundsException.class);
		thrown.expectMessage("transientGridRefs of left only has 5 elements");
		loadCouplingXml();
		getGridName(LEFT, 5);
		thrown.expectMessage("transientGridRefs of right only has 5 elements");
		getGridName(RIGHT, 5);
	}

	@Test
	public void testGetTransientGridRefs() {
		loadCouplingXml();
		assertTrue(getTransientGridRefs(LEFT).equals(transientGridRefLeft));
		assertTrue(getTransientGridRefs(RIGHT).equals(transientGridRefRight));
	}

	@Test
	public void testGetComponentTransientGridRefs() {
		loadCouplingXml();
		Map<Integer, TransientGridRef> componentTransientGridRefs = 
				new HashMap<Integer, TransientGridRef>();
		for (TransientGridRef tgr : transientGridRefLeft) {
			componentTransientGridRefs.put(tgr.getId(), tgr);
		}
		assertTrue(getComponentTransientGridRefs(LEFT).equals(
				componentTransientGridRefs));
		componentTransientGridRefs.clear();
		for (TransientGridRef tgr : transientGridRefRight) {
			componentTransientGridRefs.put(tgr.getId(), tgr);
		}
		assertTrue(getComponentTransientGridRefs(RIGHT).equals(
				componentTransientGridRefs));
	}

	@Test
	public void testGetTransients() {
		loadCouplingXml();
		Map<Integer, Transient> transients = new HashMap<Integer, Transient>();
		transients.put(1, new Transient(1, "sea_surface_temperature"));
		transients.put(2, new Transient(2, "wind_speed"));
		transients.put(3, new Transient(3, "water_flux_into_sea_water"));
		transients.put(4, new Transient(4, "grid_eastward_wind"));
		transients.put(5, new Transient(5, "grid_northward_wind"));
		transients.put(6, new Transient(6, "std_name_1"));
		transients.put(7, new Transient(7, "std_name_2"));
		transients.put(8, new Transient(8, "std_name_3"));
		transients.put(9, new Transient(9, "std_name_4"));
		assertTrue(getTransients().equals(transients));
	}

	@Test
	public void testGetGrids() {
		loadCouplingXml();
		Map<Integer, Grid> grids = new HashMap<Integer, Grid>();
		grids.put(1, new Grid(1, "grid1"));
		grids.put(2, new Grid(2, "grid2"));
		grids.put(3, new Grid(3, "grid3"));
		grids.put(4, new Grid(4, "grid4"));
		grids.put(5, new Grid(5, "grid5"));
		grids.put(6, new Grid(6, "grid6"));
		assertTrue(getGrids().equals(grids));
	}

	@Test
	public void testHasLastSelectedTransient() {
		loadCouplingXml();
		assertFalse(hasLastSelectedTransient(LEFT));
		assertFalse(hasLastSelectedTransient(RIGHT));
		left.lastSelectedTransientPanelIndex = 1;
		assertTrue(hasLastSelectedTransient(LEFT));
		right.lastSelectedTransientPanelIndex = 1;
		assertTrue(hasLastSelectedTransient(RIGHT));
	}

	@Test
	public void testGetLastSelectedTransientPanelIndex() {
		loadCouplingXml();
		assertTrue(getLastSelectedTransientPanelIndex(LEFT) == NONE);
		assertTrue(getLastSelectedTransientPanelIndex(RIGHT) == NONE);
		left.lastSelectedTransientPanelIndex = 1;
		assertTrue(getLastSelectedTransientPanelIndex(LEFT) == 1);
		right.lastSelectedTransientPanelIndex = 1;
		assertTrue(getLastSelectedTransientPanelIndex(RIGHT) == 1);
	}

	@Test
	public void testSetLastSelectedTransientPanelIndex() {
		loadCouplingXml();
		setLastSelectedTransientPanelIndex(LEFT, 2);
		assertTrue(left.lastSelectedTransientPanelIndex == 2);
		setLastSelectedTransientPanelIndex(RIGHT, 2);
		assertTrue(right.lastSelectedTransientPanelIndex == 2);
	}

	@Test
	public void testResetLastSelectedTransientPanelIndex() {
		loadCouplingXml();
		setLastSelectedTransientPanelIndex(LEFT, 3);
		resetLastSelectedTransientPanelIndex(LEFT);
		assertTrue(left.lastSelectedTransientPanelIndex == NONE);
		setLastSelectedTransientPanelIndex(RIGHT, 4);
		resetLastSelectedTransientPanelIndex(RIGHT);
		assertTrue(right.lastSelectedTransientPanelIndex == NONE);
	}

	@Test
	public void testIsConnected() {
		loadCouplingXml();
		assertTrue(isConnected(LEFT, 0));
		assertFalse(isConnected(LEFT, 1));
		assertTrue(isConnected(LEFT, 2));
		assertFalse(isConnected(LEFT, 3));
		assertFalse(isConnected(LEFT, 4));
		assertTrue(isConnected(RIGHT, 0));
		assertFalse(isConnected(RIGHT, 1));
		assertTrue(isConnected(RIGHT, 2));
		assertFalse(isConnected(RIGHT, 3));
		assertFalse(isConnected(RIGHT, 4));
	}

	@Test
	public void testIsSource() {
		loadCouplingXml();
		assertTrue(isSource(LEFT, 0));
		assertFalse(isSource(LEFT, 1));
		assertFalse(isSource(LEFT, 2));
		assertFalse(isSource(LEFT, 3));
		assertFalse(isSource(LEFT, 4));
		assertFalse(isSource(RIGHT, 0));
		assertFalse(isSource(RIGHT, 1));
		assertTrue(isSource(RIGHT, 2));
		assertFalse(isSource(RIGHT, 3));
		assertFalse(isSource(RIGHT, 4));
	}
	
	// TODO test connections

	@Ignore("TODO")
	public void testGetConnection() {
		loadCouplingXml();

//		// source align = LEFT, source index = 0
//		Connection connection = getConnection(LEFT, 0);
//		assertTrue(connection.getSourceAlign() == LEFT);
//		assertTrue(connection.getTargetAlign() == RIGHT);
//		assertTrue(connection.getSourceIndex() == 0);
//		assertTrue(connection.getTargetIndices().equals(
//				Arrays.asList(new Integer(0))));
//
//		// target align = RIGHT, target index = 0
//		Connection connection1 = getConnection(RIGHT, 0);
//		assertTrue(connection1.equals(connection));
//
//		// target align = LEFT, target index = 2
//		Connection connection2 = getConnection(LEFT, 2);
//		assertTrue(connection2.getTargetAlign() == LEFT);
//		assertTrue(connection2.getSourceAlign() == RIGHT);
//		assertTrue(connection2.getTargetIndices().equals(
//				Arrays.asList(new Integer(2))));
//		assertTrue(connection2.getSourceIndex() == 2);
//
//		// source align = RIGHT, source index = 2
//		Connection connection3 = getConnection(RIGHT, 2);
//		assertTrue(connection3.equals(connection2));
//
//		// connection does not exist
//		Connection connection4 = getConnection(LEFT, 1);
//		assertTrue(connection4 == null);
	}

//	@Test
//	public void testSetConnection() {
//		loadCouple();
//
//		// source: LEFT, 4; target: RIGHT, 4
//		left.lastSelectedTransientPanelIndex = 4;
//		setConnection(RIGHT, 4);
//		Connection connection = getConnection(LEFT, 4);
//		assertTrue(connection.getSourceAlign() == LEFT);
//		assertTrue(connection.getTargetAlign() == RIGHT);
//		assertTrue(connection.getSourceIndex() == 4);
//		assertTrue(connection.getTargetIndices().equals(
//				Arrays.asList(new Integer(4))));
//	}
//
//	@Test
//	public void testSetConnectionException() {
//		thrown.expect(Error.class);
//		thrown.expectMessage("Cannot create connection.");
//		loadCouple();
//		setConnection(LEFT, 1);
//		setConnection(RIGHT, 3);
//
//	}
//
//	@Test
//	public void testSetConnectionException_IndexOutOfBounds() {
//		thrown.expect(IndexOutOfBoundsException.class);
//		thrown.expectMessage("transientGridRefs of left only has 5 elements");
//		loadCouple();
//		right.lastSelectedTransientPanelIndex = 5;
//		setConnection(LEFT, 5);
//	}
//
//	@Test
//	public void testRemoveConnection() {
//		loadCouple();
//
//		// source: LEFT, 0; target: right, 0
//		assertTrue(getConnection(LEFT, 0) != null);
//		removeConnection(LEFT, 0);
//		assertTrue(getConnection(LEFT, 0) == null);
//		assertTrue(getConnection(RIGHT, 0) == null);
//
//		// source: RIGHT, 2; target: left, 2
//		assertTrue(getConnection(LEFT, 2) != null);
//		removeConnection(LEFT, 2);
//		assertTrue(getConnection(LEFT, 2) == null);
//		assertTrue(getConnection(RIGHT, 2) == null);
//	}

	@Ignore
	public void testSetCouplingDataStringStringStringListOfString() {
		fail("Not yet implemented");
	}

	@Ignore
	public void testSetCouplingDataStringStringStringIntIntIntStringInt() {
		fail("Not yet implemented");
	}

	@Ignore
	public void testSetCouplingDataStringStringStringDoubleStringBooleanBoolean() {
		fail("Not yet implemented");
	}

	/**
	 * Loads coupling from XML file.
	 */
	private void loadCouplingXml() {
		try {
			Coupling coupling = new XmlDomHandler(COUPLING).buildCoupling();
			loadCoupling(coupling);
		} catch (XmlDomHandlerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}
}
