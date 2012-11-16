/**
 * @file XmlDomHandler.java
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

package xml;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.ParserConfigurationException;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.xml.sax.ErrorHandler;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

import xml.Couple;
import xml.Interpolation;
import xml.TransientCouple;

/**
 * @author teresa
 *
 * TODO validation with local file
 */
public class XmlDomHandler {
	
	private static final String WARNING = "WARNING: ";
	private static final String ERROR = "ERROR: ";
	private static final String FATAL = "FATAL ERROR: ";
	
	private Document dom;
	private Schema schema;
	
	private enum Schema {
		COUPLING, COMPONENT
	}
	
	/**
	 * Test
	 * @param filename
	 */
	public XmlDomHandler(String filename) {
		parseXML(filename);
	}

	public void parseXML(String filename) {
		DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
		factory.setValidating(true);
		factory.setNamespaceAware(true);
		// TODO validate against local schema file
		factory.setAttribute(
				"http://java.sun.com/xml/jaxp/properties/schemaLanguage", 
				"http://www.w3.org/2001/XMLSchema");
		try {
			DocumentBuilder builder = factory.newDocumentBuilder();
			builder.setErrorHandler(new SimpleErrorHandler());
			dom = builder.parse(filename);
			getSchema();			
		} catch (ParserConfigurationException e) {
			throw new Error(e); 
		} catch (SAXException e) {
			throw new Error(e); 
		} catch (IOException e) {
			throw new Error(e); 
		}
	}
	
	public Component buildComponent() {
		NodeList ids = dom.getElementsByTagName(Dom.ID);
		String id = ids.item(0).getTextContent();
		NodeList names = dom.getElementsByTagName(Dom.NAME);
		String name = names.item(0).getTextContent();
		NodeList models = dom.getElementsByTagName(Dom.MODEL);
		String model = models.item(0).getTextContent();
		NodeList simulateds = dom.getElementsByTagName(Dom.SIMULATED);
		String simulated = simulateds.item(0).getTextContent();

		Map<Integer, String> transients = new HashMap<Integer, String>();
		NodeList transientNodes = dom.getElementsByTagName(Dom.TRANSIENT);
		for (int i = 0; i < transientNodes.getLength(); i++) {
			Element transientElement = (Element) transientNodes.item(i);
			String idAttribute = transientElement
					.getAttribute(Dom.Attribute.ID);
			String standardNameAttribute = transientElement
					.getAttribute(Dom.Attribute.TRANSIENT_STANDARD_NAME);
			transients.put(new Integer(idAttribute), standardNameAttribute);
		}

		Map<Integer, String> grids = new HashMap<Integer, String>();
		NodeList gridNodes = dom.getElementsByTagName(Dom.GRID);
		for (int i = 0; i < gridNodes.getLength(); i++) {
			Element gridElement = (Element) gridNodes.item(i);
			String idAttribute = gridElement.getAttribute(Dom.Attribute.ID);
			String nameValue = gridElement.getTextContent();
			grids.put(new Integer(idAttribute), nameValue);
		}

		Component component = new Component(id, name, model, simulated,
				transients, grids);
		return component;
	}
	
	// TODO test
	/**
	 * Converts Dom to Coupling representation of &lt;coupling&gt; element of 
	 * coupling xml.<br>
	 * 
	 * XmlDomHandler instance has to hold dom representation of coupling xml 
	 * document that satisfies coupling.xsd. See {@link #XmlDomHandler(String) XmlDomHandler()}.
	 * 
	 * @return Coupling representation of xml represented in DOM
	 */
	public Coupling buildCoupling() {
		
		// <components>
		NodeList componentNodes = dom.getElementsByTagName(Dom.COMPONENT);
		List<Component> components = new ArrayList<Component>();
		for (int i = 0; i < componentNodes.getLength(); i++) {
			Element componentElement = (Element) componentNodes.item(i);
			String id = componentElement.getAttribute(Dom.Attribute.ID);
			String name = componentElement.getElementsByTagName(Dom.NAME)
					.item(0).getTextContent();
			String model = componentElement.getElementsByTagName(Dom.MODEL).item(0).getTextContent();
			String simulated = componentElement.getElementsByTagName(Dom.SIMULATED).item(0).getTextContent();
			Element timestepElement = (Element) componentElement.getElementsByTagName(Dom.TIMESTEP).item(0);
			int timestep = Integer.parseInt(timestepElement.getTextContent());
			String timestepUnit = timestepElement.getAttribute(Dom.Attribute.UNIT);
			
			NodeList transientNodes = componentElement.getElementsByTagName(Dom.TRANSIENT);
			Map<Integer, Integer> transientRefs = new HashMap<Integer, Integer>();
			for (int j = 0; j < transientNodes.getLength(); j++) {
				Element transientElement = (Element) transientNodes.item(j);
				Integer transientIdRef = Integer.parseInt(transientElement.getAttribute(Dom.Attribute.ID_REF));
				Integer gridIdRef = Integer.parseInt(transientElement.getAttribute(Dom.Attribute.USES_GRID));
				transientRefs.put(transientIdRef, gridIdRef);
			}
			
			Component component = new Component(id, name, model, simulated, timestep, timestepUnit, transientRefs);
			components.add(component);
		}
		
		// <transients>
		NodeList transientsElements = dom.getElementsByTagName(Dom.TRANSIENTS);
		Element transientsElement = null;
		for (int i = 0; i < transientsElements.getLength(); i++) {
			Element candidate = (Element) transientsElements.item(i);
			if (candidate.getParentNode().getNodeName().equals(Dom.COUPLING)) {
				transientsElement = candidate;
			}
		}
		NodeList transientNodes = transientsElement.getElementsByTagName(Dom.TRANSIENT);
		Map<Integer, String> transients = new HashMap<Integer, String>();
		for (int i = 0; i < transientNodes.getLength(); i++) {
			Element transientElement = (Element) transientNodes.item(i);
			Integer id = Integer.parseInt(transientElement.getAttribute(Dom.Attribute.ID));
			String transientStandardName = transientElement.getAttribute(Dom.Attribute.TRANSIENT_STANDARD_NAME);
			transients.put(id, transientStandardName);
		}
		
		// <grids>
		Element gridsElement = (Element) dom.getElementsByTagName(Dom.GRIDS).item(0);
		NodeList gridNodes = gridsElement.getElementsByTagName(Dom.GRID);
		Map<Integer, String> grids = new HashMap<Integer, String>();
		for (int i = 0; i < gridNodes.getLength(); i++) {
			Element gridElement = (Element) gridNodes.item(i);
			Integer id = Integer.parseInt(gridElement.getAttribute(Dom.Attribute.ID));
			String aliasName = gridElement.getAttribute(Dom.Attribute.ALIAS_NAME);
			grids.put(id, aliasName);
		}
		
		// <couples>
		Element couplesElement = (Element) dom.getElementsByTagName(Dom.COUPLES).item(0);
		NodeList coupleNodes = couplesElement.getElementsByTagName(Dom.COUPLE);
		List<Couple> couples = new ArrayList<Couple>();
		for (int i = 0; i < coupleNodes.getLength(); i++) {
			Element coupleElement = (Element) coupleNodes.item(i);
			Element component1Element = (Element) coupleElement.getElementsByTagName(Dom.COMPONENT1).item(0);
			int component1id = Integer.parseInt(component1Element.getAttribute(Dom.Attribute.COMPONENT_ID));
			Element component2Element = (Element) coupleElement.getElementsByTagName(Dom.COMPONENT2).item(0);
			int component2id = Integer.parseInt(component2Element.getAttribute(Dom.Attribute.COMPONENT_ID));
			
			// <transient_couples>
			List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();
			NodeList transientCoupleNodes = coupleElement.getElementsByTagName(Dom.TRANSIENT_COUPLE);
			for (int j = 0; j < transientCoupleNodes.getLength(); j++) {
				Element transientCoupleElement = (Element) transientCoupleNodes.item(j);
				int transientId = Integer.parseInt(transientCoupleElement.getAttribute(Dom.Attribute.TRANSIENT_ID));
				Element sourceElement = (Element) transientCoupleElement.getElementsByTagName(Dom.SOURCE).item(0);
				int source = Integer.parseInt(sourceElement.getAttribute(Dom.Attribute.COMPONENT_REF));
				Element targetElement = (Element) transientCoupleElement.getElementsByTagName(Dom.TARGET).item(0);
				int target = Integer.parseInt(targetElement.getAttribute(Dom.Attribute.COMPONENT_REF));
				Element couplingPeriodElement = (Element) transientCoupleElement.getElementsByTagName(Dom.COUPLING_PERIOD).item(0);
				String couplingPeriodUnit = couplingPeriodElement.getAttribute(Dom.Attribute.UNIT);
				String couplingPeriodOperation = couplingPeriodElement.getAttribute(Dom.Attribute.OPERATION);
				int couplingPeriod = Integer.parseInt(couplingPeriodElement.getTextContent());
				Element lagElement = (Element) transientCoupleElement.getElementsByTagName(Dom.LAG).item(0);
				String lagUnit = lagElement.getAttribute(Dom.Attribute.UNIT);
				int lag = Integer.parseInt(lagElement.getTextContent());
				Element interpolationRequirementsElement = (Element) transientCoupleElement.getElementsByTagName(Dom.INTERPOLATION_REQUIREMENTS).item(0);
				int interpolationDoneBy = Integer.parseInt(interpolationRequirementsElement.getAttribute(Dom.Attribute.INTERPOLATION_DONE_BY));
				
				// <interpolation>
				List<Interpolation> interpolations = new ArrayList<Interpolation>();
				NodeList interpolationNodes = interpolationRequirementsElement.getElementsByTagName(Dom.INTERPOLATION);
				for (int k = 0; k < interpolationNodes.getLength(); k++) {
					Element interpolationElement = (Element) interpolationNodes.item(k);
					String method = interpolationElement.getAttribute(Dom.Attribute.METHOD);
					
					List<String[]> attributes = new ArrayList<String[]>();
					NamedNodeMap attributeNodes = interpolationElement.getAttributes();
					int number = attributeNodes.getLength();
					if (number > 1) {
						for (int l = 1; k < number; k++) {
							Node attributeNode = attributeNodes.item(l);
							String attributeName = attributeNode.getNodeName();
							String attributeValue = attributeNode.getTextContent();
							String[] attribute = new String[]{attributeName, attributeValue};
							attributes.add(attribute);
						}
					}
					
					Interpolation interpolation = new Interpolation(method, attributes);
					interpolations.add(interpolation);
				}
				
				Element maskValueElement = (Element) transientCoupleElement.getElementsByTagName(Dom.MASK_VALUE).item(0);
				Double maskValue = null;
				if (maskValueElement != null) {
					maskValue = Double.parseDouble(maskValueElement.getTextContent());
				}
				Element debugModeElement = (Element) transientCoupleElement.getElementsByTagName(Dom.DEBUG_MODE).item(0);
				String debugOutputDoneBy = debugModeElement.getAttribute(Dom.Attribute.OUTPUT_DONE_BY);
				boolean debugOutputBeforeInterpolation = Boolean.parseBoolean(debugModeElement.getAttribute(Dom.Attribute.BEFORE_INTERPOLATION));
				Element enforceWriteRestartElement = (Element) transientCoupleElement.getElementsByTagName(Dom.ENFORCE_WRITE_RESTART).item(0);
				boolean enforceWriteRestart = Boolean.parseBoolean(enforceWriteRestartElement.getTextContent());
				
				TransientCouple transientCouple = new TransientCouple(transientId, source, target, couplingPeriod, couplingPeriodUnit, couplingPeriodOperation, lag, lagUnit, interpolationDoneBy, interpolations, maskValue, debugOutputDoneBy, debugOutputBeforeInterpolation, enforceWriteRestart);
				transientCouples.add(transientCouple);
			}
			
			Couple couple = new Couple(component1id, component2id, transientCouples);
			couples.add(couple);
		}
		
		Coupling coupling = new Coupling(components, transients, grids, couples);
		return coupling;
	}

	// TODO make it write on Panel
	public class SimpleErrorHandler implements ErrorHandler {
		@Override
	    public void warning(SAXParseException e) throws SAXException {
	        System.err.println(WARNING + e.getMessage());
	    }

		@Override
	    public void error(SAXParseException e) throws SAXException {
	        System.err.println(ERROR + e.getMessage());
	    }

		@Override
	    public void fatalError(SAXParseException e) throws SAXException {
	        System.err.println(FATAL + e.getMessage());
	    }
	}
	
	public boolean isCoupling() {
		return schema == Schema.COUPLING;
	}
	
	public boolean isComponent() {
		return schema == Schema.COMPONENT;
	}

	private void getSchema() {
		String rootName = dom.getDocumentElement().getNodeName();
		if (rootName.equals("coupling")) {
			schema = Schema.COUPLING;
		} else if (rootName.equals("component")) {
			schema = Schema.COMPONENT;
		} else {
			throw new Error(
					"Root element should either be 'coupling' or 'component' but is '"
							+ rootName + "'.");
		}
	}
	
}
