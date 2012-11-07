package junit;

import static org.junit.Assert.*;

import org.junit.Ignore;
import org.junit.Test;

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

	@Ignore("Not yet implemented")
	public void testBuildCoupling() {
		fail("Not yet implemented");
	}

}
