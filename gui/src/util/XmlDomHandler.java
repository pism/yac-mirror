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

package util;

import gui.GuiController.Connector;
import gui.GuiController.Half;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import javax.swing.JPanel;
import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.ParserConfigurationException;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerConfigurationException;
import javax.xml.transform.TransformerException;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamResult;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.xml.sax.ErrorHandler;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

import xml.Component;
import xml.Couple;
import xml.Coupling;
import xml.Dom;
import xml.Interpolation;
import xml.TransientCouple;
import xml.Dom.Schema;

/**
 * Handler for xml DOM representations.
 * 
 * <br>
 * Instance holds DOM representation of either coupling xml or component xml.
 * 
 * <br>
 * Handles file I/O of xml files.
 *
 * <br><br>
 * TODO validation with local file
 */
public class XmlDomHandler {
	
	private static final String WARNING = "WARNING: ";
	private static final String ERROR = "ERROR: ";
	private static final String FATAL = "FATAL ERROR: ";
	
	private Document dom;
	private Schema schema;
	
//	/**
//	 * Dom can either satisfy coupling.xsd or component.xsd.
//	 */
//	private enum Schema {
//		COUPLING, COMPONENT
//	}
	
	/**
	 * TODO Test
	 * @param filename xml file to be parsed into DOM
	 */
	public XmlDomHandler(String filename) {
		parseXML(filename);
	}

	/**
	 * Parses xml file and saves content in DOM.
	 * 
	 * @param filename
	 */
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
	
	/**
	 * Creates Component Java representation from DOM.
	 * 
	 * @return Java Component representation
	 */
	public Component buildComponent() {
		NodeList ids = dom.getElementsByTagName(Dom.ID);
		int id = Integer.parseInt(ids.item(0).getTextContent());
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
		
		Map<Integer, Integer> transientRefs = new HashMap<Integer, Integer>();
		NodeList transientRefNodes = dom.getElementsByTagName(Dom.TRANSIENT_REF);
		for (int i = 0; i < transientRefNodes.getLength(); i++) {
			Element transientRefElement = (Element) transientRefNodes.item(i);
			String idRefAttribute = transientRefElement.getAttribute(Dom.Attribute.ID_REF);
			String usesGridAttribute = transientRefElement.getAttribute(Dom.Attribute.USES_GRID);
			transientRefs.put(new Integer(idRefAttribute), new Integer(usesGridAttribute));
		}

		Component component = new Component(id, name, model, simulated,
				transientRefs, transients, grids);
		return component;
	}
	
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
		Map<Integer, Component> components = new HashMap<Integer, Component>();
		for (int i = 0; i < componentNodes.getLength(); i++) {
			Element componentElement = (Element) componentNodes.item(i);
			int id = Integer.parseInt(componentElement.getAttribute(Dom.Attribute.ID));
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
			components.put(id, component);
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
	/**
	 * Error handler for SAXParser.
	 * 
	 * <br>
	 * Outputs error messages on System.err.
	 */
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
	
	/**
	 * @return true if DOM satisfies coupling.xsd
	 */
	public boolean isCoupling() {
		return schema == Schema.COUPLING;
	}
	
	/**
	 * @return true if DOM satisfies component.xsd
	 */
	public boolean isComponent() {
		return schema == Schema.COMPONENT;
	}
	
	/**
	 * Saves coupling configuration specified by GUI to xml file.
	 * 
	 * @param leftComponent		left ComponentPanel with coupling configuration
	 * @param rightComponent	right ComponentPanel with coupling configuration
	 * @param destination		file where to save content
	 */
	public static void saveCurrentCoupling(File destination, Half leftModel, 
			Half rightModel) {
		
		Component componentModelLeft = leftModel.getComponent();
		Component componentModelRight = rightModel.getComponent();
		
		try {
			// instances for building the xml document
			DocumentBuilderFactory docFactory = DocumentBuilderFactory
					.newInstance();
			DocumentBuilder docBuilder = docFactory.newDocumentBuilder();

			// building the tree
			// root element: <coupling>
			Document doc = docBuilder.newDocument();
			Element rootElement = doc.createElement(Dom.COUPLING);
			doc.appendChild(rootElement);
			
			// first level elements: 
			// <components>, <transients>, <grids>, <couples>
			Element componentsElement = doc.createElement(Dom.COMPONENTS);
			rootElement.appendChild(componentsElement);
			Element transientsElement = doc.createElement(Dom.TRANSIENTS);
			rootElement.appendChild(transientsElement);
			Element gridsElement = doc.createElement(Dom.GRIDS);
			rootElement.appendChild(gridsElement);
			Element couplesElement = doc.createElement(Dom.COUPLES);
			rootElement.appendChild(couplesElement);
			
			// <component>
			Element component1 = doc.createElement(Dom.COMPONENT);
			componentsElement.appendChild(component1);	
			component1.setAttribute("id", String.valueOf(componentModelLeft.getId()));
			Element component2 = doc.createElement(Dom.COMPONENT);
			componentsElement.appendChild(component2);
			component2.setAttribute("id", String.valueOf(componentModelRight.getId()));
			
			// <name>
			Element name1 = doc.createElement(Dom.NAME);
			name1.setTextContent(componentModelLeft.getName());
			component1.appendChild(name1);
			Element name2 = doc.createElement(Dom.NAME);
			name2.setTextContent(componentModelRight.getName());
			component2.appendChild(name2);
			
			// <model>
			Element model1 = doc.createElement(Dom.MODEL);
			model1.setTextContent(componentModelLeft.getModel());
			component1.appendChild(model1);
			Element model2 = doc.createElement(Dom.MODEL);
			model2.setTextContent(componentModelRight.getModel());
			component2.appendChild(model2);
			
			// <simulated>
			Element simulated1 = doc.createElement(Dom.SIMULATED);
			simulated1.setTextContent(componentModelLeft.getSimulated());
			component1.appendChild(simulated1);
			Element simulated2 = doc.createElement(Dom.SIMULATED);
			simulated2.setTextContent(componentModelRight.getSimulated());
			component2.appendChild(simulated2);
			
			// <timestep>
			// TODO this comes from the gui
			Element timestep1 = doc.createElement(Dom.TIMESTEP);
			timestep1.setTextContent(Dom.Default.TIMESTEP);
			timestep1.setAttribute(Dom.Attribute.UNIT, 
					Dom.Default.TIMESTEP_ATTR_UNIT);
			component1.appendChild(timestep1);
			Element timestep2 = doc.createElement(Dom.TIMESTEP);
			timestep2.setTextContent(Dom.Default.TIMESTEP);
			timestep2.setAttribute(Dom.Attribute.UNIT, 
					Dom.Default.TIMESTEP_ATTR_UNIT);
			component2.appendChild(timestep2);
			
			// <transient>
			Map<Integer, String> transients1 = componentModelLeft.getTransients();
			Map<Integer, String> transients2 = componentModelRight.getTransients();	
			Map<Integer, String> allTransients = new HashMap<Integer, String>();
			allTransients.putAll(transients1);
			allTransients.putAll(transients2);	// existing transients are overwritten
			// in <transients>
			List<Integer> ids = new ArrayList<Integer>(allTransients.keySet());
			Collections.sort(ids);
			for (Integer id : ids) {
				Element transientElement = doc.createElement(Dom.TRANSIENT);
				transientElement.setAttribute(Dom.Attribute.ID, id.toString());
				transientElement.setAttribute(
						Dom.Attribute.TRANSIENT_STANDARD_NAME,
						allTransients.get(id));
				transientsElement.appendChild(transientElement);
			}
			// in <component> no. 1
			ids.clear();
			ids.addAll(transients1.keySet());
			Collections.sort(ids);
			for (Integer id : ids) {
				Element transientElement = doc.createElement(Dom.TRANSIENT);
				transientElement.setAttribute(Dom.Attribute.ID_REF,
						id.toString());
				
				int usesGrid = componentModelLeft.getTransientRefs().get(id);
				transientElement.setAttribute(Dom.Attribute.USES_GRID, String.valueOf(usesGrid));
				// TODO uses_grid comes from the GUI
				// transientElement.setAttribute(Dom.Attribute.USES_GRID, "0");
				component1.appendChild(transientElement);
			}
			// in <component> no. 2
			ids.clear();
			ids.addAll(transients2.keySet());
			Collections.sort(ids);
			for (Integer id : ids) {
				Element transientElement = doc.createElement(Dom.TRANSIENT);
				transientElement.setAttribute(Dom.Attribute.ID_REF,
						id.toString());
				// TODO uses_grid comes from the GUI
				// transientElement.setAttribute(Dom.Attribute.USES_GRID, "0");
				component2.appendChild(transientElement);
			}
			
			// <grid>
			Map<Integer, String> allGrids = componentModelLeft.getGrids();
			allGrids.putAll(componentModelRight.getGrids());
			ids.clear();
			ids.addAll(allGrids.keySet());
			Collections.sort(ids);
			for (Integer id : ids) {
				Element gridElement = doc.createElement(Dom.GRID);
				gridElement.setAttribute(Dom.Attribute.ID, id.toString());
				gridElement.setAttribute(Dom.Attribute.ALIAS_NAME,
						allGrids.get(id));
				gridsElement.appendChild(gridElement);
			}
			
			// <couple>
			Element coupleElement = doc.createElement(Dom.COUPLE);
			couplesElement.appendChild(coupleElement);
			Element component1Element = doc.createElement(Dom.COMPONENT1);
			component1Element.setAttribute(Dom.Attribute.COMPONENT_ID, String.valueOf(componentModelLeft.getId()));
			coupleElement.appendChild(component1Element);
			Element component2Element = doc.createElement(Dom.COMPONENT2);
			component2Element.setAttribute(Dom.Attribute.COMPONENT_ID, String.valueOf(componentModelRight.getId()));
			coupleElement.appendChild(component2Element);
			
			// TODO get data from GUI
			// <transient_couples>
			List<Connector> connections = leftModel.getConnections();
			for (Connector connector : connections) {
				if (connector.isConnected()) {
					int thisTransientId = connector.getId();
					int thatTransientId = connector.getConnection().getId();
					if (thisTransientId != thatTransientId) {
						// TODO disable in GUI; is it really impossible?
						System.err.println(WARNING + "Transients with different ids have been connected");
					}
					// TODO enable direction
					int sourceComponentId = componentModelLeft.getId();
					int targetComponentId = componentModelRight.getId();
					// TODO set by GUI
					int couplingPeriod = Integer.parseInt(Dom.Default.COUPLING_PERIOD);
					String couplingPeriodUnit = Dom.Default.COUPLING_PERIOD_UNIT;
					String couplingOperation = Dom.Default.COUPLING_OPERATION;
					int lag = Integer.parseInt(Dom.Default.LAG);
					String lagUnit = Dom.Default.LAG_UNIT;
					int interpolationDoneBy = 1; // TODO !
					List<Interpolation> interpolations = new ArrayList<Interpolation>();
					String debugOutputDoneBy = Dom.Default.DEBUG_OUTPUT_DONE_BY;
					boolean debugOutputBeforeInterpolation = false;
					boolean enforceWriteRestart = false;
					
					// <transient_couple>
					Element transientCoupleElement = doc.createElement(Dom.TRANSIENT_COUPLE);
					transientCoupleElement.setAttribute(Dom.Attribute.TRANSIENT_ID, String.valueOf(thisTransientId));
					coupleElement.appendChild(transientCoupleElement);
					
					// <source>
					Element sourceElement = doc.createElement(Dom.SOURCE);
					sourceElement.setAttribute(Dom.Attribute.COMPONENT_REF, String.valueOf(sourceComponentId));
					transientCoupleElement.appendChild(sourceElement);
					// <target>
					Element targetElement = doc.createElement(Dom.TARGET);
					targetElement.setAttribute(Dom.Attribute.COMPONENT_REF, String.valueOf(targetComponentId));
					transientCoupleElement.appendChild(sourceElement);
					
					// <coupling_period>
					Element couplingPeriodElement = doc.createElement(Dom.COUPLING_PERIOD);
					couplingPeriodElement.setTextContent(String.valueOf(couplingPeriod));
					couplingPeriodElement.setAttribute(Dom.Attribute.UNIT, couplingPeriodUnit);
					couplingPeriodElement.setAttribute(Dom.Attribute.OPERATION, couplingOperation);
					transientCoupleElement.appendChild(couplingPeriodElement);
					
					// <lag>
					Element lagElement = doc.createElement(Dom.LAG);
					lagElement.setTextContent(String.valueOf(lag));
					lagElement.setAttribute(Dom.Attribute.UNIT, lagUnit);
					transientCoupleElement.appendChild(lagElement);
					
					// <interpolation_requirements>
					Element interpolationRequirementsElement = doc.createElement(Dom.INTERPOLATION_REQUIREMENTS);
					interpolationRequirementsElement.setAttribute(Dom.Attribute.INTERPOLATION_DONE_BY, String.valueOf(interpolationDoneBy));
					transientCoupleElement.appendChild(interpolationRequirementsElement);
					// TODO interpolation methods
					
					// <mask_value> TODO
					
					// <debug_mode>
					Element debugModeElement = doc.createElement(Dom.DEBUG_MODE);
					debugModeElement.setAttribute(Dom.Attribute.OUTPUT_DONE_BY, debugOutputDoneBy);
					transientCoupleElement.appendChild(debugModeElement);
					// TODO before_interpolation
					
					// <enforce_write_restart>
					Element enforceWriteRestartElement = doc.createElement(Dom.ENFORCE_WRITE_RESTART);
					enforceWriteRestartElement.setTextContent(String.valueOf(enforceWriteRestart));
					transientCoupleElement.appendChild(enforceWriteRestartElement);
				}
			}

			// write to xml file
			TransformerFactory transformerFactory = TransformerFactory
					.newInstance();
			Transformer transformer = transformerFactory.newTransformer();
			// TODO better way to do line breaks and indentation?
			transformer.setOutputProperty(OutputKeys.INDENT, "yes");
			transformer.setOutputProperty(
					"{http://xml.apache.org/xslt}indent-amount", "3");
			DOMSource source = new DOMSource(doc);
			// TODO test if file == null
			StreamResult result = new StreamResult(destination);
			transformer.transform(source, result);
			System.out.println("File saved!");
			
		} catch (ParserConfigurationException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (TransformerConfigurationException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (TransformerException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}		
	}
	
	/**
	 * Open coupling xml and load coupling configuration into GUI.
	 * 
	 * <br>
	 * TODO implement
	 * @param parent CouplingGui where configuration will be loaded to
	 */
	public static void openCoupling(JPanel parent) {
		OpenFileChooser fileChooser = new OpenFileChooser(parent);
		File file = fileChooser.chooseFile();
		
		// extract components
		// extract coupling information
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
