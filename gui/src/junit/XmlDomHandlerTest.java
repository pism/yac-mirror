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
import xml.Grid;

/**
 * @author teresa
 * 
 */
public class XmlDomHandlerTest {

	private final static String COUPLING_FILE = "res/xml/coupling.xml";
	private final static String COMPONENT_FILE = "res/xml/component1.xml";

	/**
	 * Test method for
	 * {@link util.XmlDomHandler#XmlDomHandler(java.lang.String)}.
	 */
	@Test
	public void testXmlDomHandler() {
		XmlDomHandler domHandler = new XmlDomHandler(COUPLING_FILE);
		assertTrue("domHandler is null", domHandler != null);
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
		// We create an XmlDomHandler that reads the file coming with this
		// application. We then assume that the created Component object is
		// carrying all child objects as members according to the specified
		// component xml file.
		XmlDomHandler domHandler = new XmlDomHandler(COMPONENT_FILE);
		Component component = domHandler.buildComponent();
		assertTrue("Component is null", component != null);
		// TODO continue tests

		// <grids>
		Map<Integer, Grid> grids = component.getGrids();
		assertTrue("grid map is null", grids != null);
		assertTrue("grid map size is expected to be 2", grids.size() == 2);
		Grid grid1 = grids.get(1);
		assertTrue("grid1 is null", grid1 != null);
		assertTrue("grid1 id is expected to be 1", grid1.getId() == 1);
		assertTrue("grid1 alias name is null", grid1.getAliasName() != null);
		assertTrue("grid1 alias name is expected to be 'R2B06' but is '"
				+ grid1.getAliasName() + "'",
				grid1.getAliasName().equals("R2B06"));
		Grid grid2 = grids.get(2);
		assertTrue("grid2 is null", grid2 != null);
		assertTrue("grid2 id is expected to be 2", grid2.getId() == 2);
		assertTrue("grid2 alias name is null", grid2.getAliasName() != null);
		assertTrue("grid2 alias name is expected to be 'R2B06_pacific' but is '"
				+ grid2.getAliasName() + "'",
				grid2.getAliasName().equals("R2B06_pacific"));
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
		XmlDomHandler domHandler = new XmlDomHandler(COUPLING_FILE);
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
