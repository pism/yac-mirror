package junit;

import static org.junit.Assert.*;

import java.util.List;
import java.util.Map;

import org.junit.Ignore;
import org.junit.Test;

import xml.Component;
import xml.Couple;
import xml.Coupling;
import xml.Interpolation;
import xml.TransientCouple;
import xml.XmlDomHandler;

public class XmlDomHandlerTest {

	private final static String EXAMPLE_COMPONENT_XML_FILEPATH = "res/xml/component1.xml";
	private final static String EXAMPLE_COUPLING_XML_FILEPATH = "res/xml/coupling.xml";
	
	XmlDomHandler handler;

	@Ignore("Not yet implemented")
	public void testXmlDomHandler() {
		fail("Not yet implemented");
	}

	@Test
	public void testParseXML() {
		handler = new XmlDomHandler(EXAMPLE_COMPONENT_XML_FILEPATH);
		assertTrue(handler != null);
		assertTrue(handler.isComponent());
		handler = new XmlDomHandler(EXAMPLE_COUPLING_XML_FILEPATH);
		assertTrue(handler != null);
		assertTrue(handler.isCoupling());
	}

	@Ignore("Not yet implemented")
	public void testBuildComponent() {
		fail("Not yet implemented");
	}

	@Test
	public void testBuildCoupling() {
		handler = new XmlDomHandler(EXAMPLE_COUPLING_XML_FILEPATH);
		Coupling coupling = handler.buildCoupling();
		assertTrue(coupling != null);
//		System.out.println(coupling);
		
		List<Component> components = coupling.getComponents();
		System.out.println(components);
		assertTrue(components != null);
		assertTrue(components.size() > 0);
		for (Component component : components) {
			assertTrue(component != null);
			assertTrue(component.getId() != null);
			assertTrue(component.getName() != null);
			assertTrue(component.getModel() != null);
			// TODO ...
		}
		
		Map<Integer, String> transients = coupling.getTransients();
		assertTrue(transients != null);
		assertTrue(transients.size() > 0);
		
		Map<Integer, String> grids = coupling.getGrids();
		assertTrue(grids != null);
		assertTrue(grids.size() > 0);
		
		List<Couple> couples = coupling.getCouples();
		assertTrue(couples != null);
		assertTrue(couples.size() > 0);
		for (Couple couple : couples) {
			List<TransientCouple> transientCouples = couple
					.getTransientCouples();
			assertTrue(transientCouples != null);
			assertTrue(transientCouples.size() > 0);
			// TODO ...
			for (TransientCouple transientCouple : transientCouples) {
				System.out.println(transientCouple);
				assertTrue(transientCouple != null);
				List<Interpolation> interpolations = transientCouple
						.getInterpolations();
				assertTrue(interpolations != null);
				assertTrue(interpolations.size() > 0);
				// TODO ...
			}
		}
	}

}
