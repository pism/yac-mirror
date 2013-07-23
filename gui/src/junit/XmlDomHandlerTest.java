/**
 * 
 */
package junit;

import static org.junit.Assert.*;

import java.util.Map;

import org.junit.Test;

import util.XmlDomHandler;
import xml.Component;
import xml.Coupling;

/**
 * @author teresa
 * 
 */
public class XmlDomHandlerTest {

	private final static String FILENAME = "res/xml/coupling.xml";

	/**
	 * Test method for
	 * {@link util.XmlDomHandler#XmlDomHandler(java.lang.String)}.
	 */
	@Test
	public void testXmlDomHandler() {
		fail("Not yet implemented");
	}

	/**
	 * Test method for {@link util.XmlDomHandler#parseXml(java.lang.String)}.
	 */
	@Test
	public void testParseXml() {
		fail("Not yet implemented");
	}

	/**
	 * Test method for {@link util.XmlDomHandler#buildComponent()}.
	 */
	@Test
	public void testBuildComponent() {
		fail("Not yet implemented");
	}

	/**
	 * Test method for {@link util.XmlDomHandler#buildCoupling()}.
	 */
	@Test
	public void testBuildCoupling() {
		// We create an XmlDomHandler that reads the file coming with this
		// application. We then assume that the created Coupling object is
		// carrying all child objects as members according to the specified
		// coupling xml file.
		XmlDomHandler domHandler = new XmlDomHandler(FILENAME);
		Coupling coupling = domHandler.buildCoupling();
		assertTrue("Coupling is null", coupling != null);

		// <components>
		Map<Integer, Component> components = coupling.getComponents();
		assertTrue("components map is null", components != null);
		assertTrue("components map size is expected to be 3",
				components.size() == 3);
		// TODO continue tests
	}

	/**
	 * Test method for
	 * {@link util.XmlDomHandler#writeCouplingToFile(java.io.File, model.Model)}
	 * .
	 */
	@Test
	public void testWriteCouplingToFile() {
		fail("Not yet implemented");
	}

}
