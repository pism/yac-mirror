/**
 * @file XmlDomHandlerTest.java
 *
 * @copyright Copyright  (C)  2013 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/>.
 */

package junit;

import static org.junit.Assert.*;

import java.util.List;
import java.util.Map;

import org.junit.Ignore;
import org.junit.Test;

import util.XmlDomHandler;
import xml.Component;
import xml.Couple;
import xml.Coupling;
import xml.Interpolation;
import xml.TransientCouple;

/**
 * JUnit tests for {@link XmlDomHandler}.
 *
 */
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
