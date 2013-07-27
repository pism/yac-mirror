package util;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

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

import model.Model;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.xml.sax.SAXException;

import xml.Component;
import xml.Couple;
import xml.Coupling;
import xml.Dates;
import xml.DebugMode;
import xml.Dom;
import xml.Dom.Schema;
import xml.Grid;
import xml.Interpolation.AbstractInterpolation;
import xml.InterpolationFactory;
import xml.Timestep;
import xml.TimestepUnit;
import xml.Transient;
import xml.TransientCouple;
import xml.TransientGridRef;

public class XmlDomHandler {

	private Document dom;
	private Schema schema;

	public XmlDomHandler(String filename) {
		parseXml(filename);
	}

	public void parseXml(String filename) {
		DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
		factory.setValidating(true);
		factory.setNamespaceAware(true);
		// TODO validate against local schema file
		factory.setAttribute(
				"http://java.sun.com/xml/jaxp/properties/schemaLanguage",
				"http://www.w3.org/2001/XMLSchema");
		try {
			DocumentBuilder builder = factory.newDocumentBuilder();
			builder.setErrorHandler(new ConsoleErrorHandler());
			dom = builder.parse(filename);
			determineSchema();
		} catch (ParserConfigurationException e) {
			throw new Error(e);
		} catch (SAXException e) {
			throw new Error(e);
		} catch (IOException e) {
			throw new Error(e);
		}
	}

	/**
	 * Returns null if DOM does not validate to component.xsd.
	 * 
	 * @return
	 */
	public Component buildComponent() {
		if (schema != Schema.COMPONENT) {
			ConsoleErrorHandler
					.error("DOM does not hold xml validating to component.xsd.");
			return null;
		}

		// <id>
		NodeList ids = dom.getElementsByTagName(Dom.ID);
		int id = Integer.parseInt(ids.item(0).getTextContent());

		// <name>
		NodeList names = dom.getElementsByTagName(Dom.NAME);
		String name = names.item(0).getTextContent();

		// <model>
		NodeList models = dom.getElementsByTagName(Dom.MODEL);
		String model = models.item(0).getTextContent();

		// <simulated>
		NodeList simulateds = dom.getElementsByTagName(Dom.SIMULATED);
		String simulated = simulateds.item(0).getTextContent();

		// <transient_grid_refs>
		Map<Integer, TransientGridRef> transientGridRefs = new HashMap<Integer, TransientGridRef>();
		NodeList transientRefNodes = dom
				.getElementsByTagName(Dom.TRANSIENT_GRID_REF);
		for (int i = 0; i < transientRefNodes.getLength(); i++) {
			Element transientRefElement = (Element) transientRefNodes.item(i);
			int tr_id = Integer.parseInt(transientRefElement
					.getAttribute(Dom.Attribute.ID));
			int idRef = Integer.parseInt(transientRefElement
					.getAttribute(Dom.Attribute.TRANSIENT_REF));
			int usesGrid = Integer.parseInt(transientRefElement
					.getAttribute(Dom.Attribute.GRID_REF));
			TransientGridRef transientGridRef = new TransientGridRef(tr_id,
					idRef, usesGrid);
			transientGridRefs.put(tr_id, transientGridRef);
		}

		// <transients>
		Map<Integer, Transient> transients = new HashMap<Integer, Transient>();
		NodeList transientNodes = dom.getElementsByTagName(Dom.TRANSIENT);
		for (int i = 0; i < transientNodes.getLength(); i++) {
			Element transientElement = (Element) transientNodes.item(i);
			int transientId = Integer.parseInt(transientElement
					.getAttribute(Dom.Attribute.ID));
			String standardNameAttribute = transientElement
					.getAttribute(Dom.Attribute.TRANSIENT_STANDARD_NAME);
			Transient newTransient = new Transient(transientId,
					standardNameAttribute);
			transients.put(transientId, newTransient);
		}

		// <grids>
		Map<Integer, Grid> grids = new HashMap<Integer, Grid>();
		NodeList gridNodes = dom.getElementsByTagName(Dom.GRID);
		for (int i = 0; i < gridNodes.getLength(); i++) {
			Element gridElement = (Element) gridNodes.item(i);
			int gridId = Integer.parseInt(gridElement
					.getAttribute(Dom.Attribute.ID));
			String aliasName = gridElement
					.getAttribute(Dom.Attribute.ALIAS_NAME);
			Grid grid = new Grid(gridId, aliasName);
			grids.put(gridId, grid);
		}

		Component component = new Component(id, name, model, simulated,
				transientGridRefs, transients, grids);
		return component;
	}

	/**
	 * Creates Coupling from xml DOM that validates to coupling.xsd.
	 * 
	 * @return Coupling or null if DOM does not validate against coupling.xml
	 */
	public Coupling buildCoupling() {
		if (schema != Schema.COUPLING) {
			ConsoleErrorHandler
					.error("DOM does not hold xml validating to coupling.xsd.");
			return null;
		}

		// <components>
		NodeList componentNodes = dom.getElementsByTagName(Dom.COMPONENT);
		Map<Integer, Component> components = new HashMap<Integer, Component>();
		for (int i = 0; i < componentNodes.getLength(); i++) {
			Element componentElement = (Element) componentNodes.item(i);

			// id="..."
			int id = Integer.parseInt(componentElement
					.getAttribute(Dom.Attribute.ID));

			// <name>
			String name = componentElement.getElementsByTagName(Dom.NAME)
					.item(0).getTextContent();

			// <model>
			String model = componentElement.getElementsByTagName(Dom.MODEL)
					.item(0).getTextContent();

			// <simulated>
			String simulated = componentElement
					.getElementsByTagName(Dom.SIMULATED).item(0)
					.getTextContent();

			// <transient_grid_refs>
			NodeList transientNodes = componentElement
					.getElementsByTagName(Dom.TRANSIENT_GRID_REF);
			Map<Integer, TransientGridRef> transientGridRefs = new HashMap<Integer, TransientGridRef>();
			for (int j = 0; j < transientNodes.getLength(); j++) {
				Element transientRefElement = (Element) transientNodes.item(j);
				int tr_id = Integer.parseInt(transientRefElement
						.getAttribute(Dom.Attribute.ID));
				int transientRef = Integer.parseInt(transientRefElement
						.getAttribute(Dom.Attribute.TRANSIENT_REF));
				int gridRef = Integer.parseInt(transientRefElement
						.getAttribute(Dom.Attribute.GRID_REF));
				TransientGridRef transientGridRef = new TransientGridRef(tr_id,
						transientRef, gridRef);
				transientGridRefs.put(tr_id, transientGridRef);
			}

			Component component = new Component(id, name, model, simulated,
					transientGridRefs);
			components.put(id, component);
		}

		// <transients>
		NodeList transientsElements = dom.getElementsByTagName(Dom.TRANSIENTS);
		Element transientsElement = null;
		for (int i = 0; i < transientsElements.getLength(); i++) {
			Element candidate = (Element) transientsElements.item(i);
			// let's only take those in <coupling>, not those in <component>
			if (candidate.getParentNode().getNodeName().equals(Dom.COUPLING)) {
				transientsElement = candidate;
			}
		}
		NodeList transientNodes = transientsElement
				.getElementsByTagName(Dom.TRANSIENT);
		Map<Integer, Transient> transients = new HashMap<Integer, Transient>();
		for (int i = 0; i < transientNodes.getLength(); i++) {
			Element transientElement = (Element) transientNodes.item(i);
			int id = Integer.parseInt(transientElement
					.getAttribute(Dom.Attribute.ID));
			String transientStandardName = transientElement
					.getAttribute(Dom.Attribute.TRANSIENT_STANDARD_NAME);
			Transient transient_ = new Transient(id, transientStandardName);
			transients.put(id, transient_);
		}

		// <grids>
		Element gridsElement = (Element) dom.getElementsByTagName(Dom.GRIDS)
				.item(0);
		NodeList gridNodes = gridsElement.getElementsByTagName(Dom.GRID);
		Map<Integer, Grid> grids = new HashMap<Integer, Grid>();
		for (int i = 0; i < gridNodes.getLength(); i++) {
			Element gridElement = (Element) gridNodes.item(i);
			int id = Integer.parseInt(gridElement
					.getAttribute(Dom.Attribute.ID));
			String aliasName = gridElement
					.getAttribute(Dom.Attribute.ALIAS_NAME);
			Grid grid = new Grid(id, aliasName);
			grids.put(id, grid);
		}

		// <dates>
		Element datesElement = (Element) dom.getElementsByTagName(Dom.DATES)
				.item(0);
		Element startDateElement = (Element) datesElement.getElementsByTagName(
				Dom.START_DATE).item(0);
		String startDate = startDateElement.getTextContent();
		Element endDateElement = (Element) datesElement.getElementsByTagName(
				Dom.END_DATE).item(0);
		String endDate = endDateElement.getTextContent();
		Dates dates = new Dates(startDate, endDate);

		// <timestep_unit>
		Element timestepUnitElement = (Element) dom.getElementsByTagName(
				Dom.TIMESTEP_UNIT).item(0);
		String timestepUnitValue = timestepUnitElement.getTextContent();
		TimestepUnit timestepUnit = TimestepUnit
				.objectFromString(timestepUnitValue);

		// <couples>
		Element couplesElement = (Element) dom
				.getElementsByTagName(Dom.COUPLES).item(0);
		NodeList coupleNodes = couplesElement.getElementsByTagName(Dom.COUPLE);
		Map<String, Couple> couples = new HashMap<String, Couple>();
		for (int i = 0; i < coupleNodes.getLength(); i++) {
			Element coupleElement = (Element) coupleNodes.item(i);

			// <component1>
			Element component1Element = (Element) coupleElement
					.getElementsByTagName(Dom.COMPONENT1).item(0);
			int component1Id = Integer.parseInt(component1Element
					.getAttribute(Dom.Attribute.COMPONENT_ID));

			// <component2>
			Element component2Element = (Element) coupleElement
					.getElementsByTagName(Dom.COMPONENT2).item(0);
			int component2Id = Integer.parseInt(component2Element
					.getAttribute(Dom.Attribute.COMPONENT_ID));

			// <transient_couple>
			List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();
			NodeList transientCoupleNodes = coupleElement
					.getElementsByTagName(Dom.TRANSIENT_COUPLE);
			for (int j = 0; j < transientCoupleNodes.getLength(); j++) {
				Element transientCoupleElement = (Element) transientCoupleNodes
						.item(j);
				int transientId = Integer.parseInt(transientCoupleElement
						.getAttribute(Dom.Attribute.TRANSIENT_ID));

				// <source>
				Element sourceElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.SOURCE).item(0);
				// TODO check if component_ref == [1,2]
				int sourceComponentRef = Integer.parseInt(sourceElement
						.getAttribute(Dom.Attribute.COMPONENT_REF));
				int sourceTransientGridRef = Integer.parseInt(sourceElement
						.getAttribute(Dom.Attribute.TRANSIENT_GRID_REF));

				// <target>
				Element targetElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.TARGET).item(0);
				int targetTransientGridRef = Integer.parseInt(targetElement
						.getAttribute(Dom.Attribute.TRANSIENT_GRID_REF));

				// <timestep>
				Element timestepElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.TIMESTEP).item(0);
				Element sourceTimestepElement = (Element) timestepElement
						.getElementsByTagName(Dom.SOURCE).item(0);
				int sourceTimestep = Integer.parseInt(sourceTimestepElement
						.getTextContent());
				Element targetTimestepElement = (Element) timestepElement
						.getElementsByTagName(Dom.TARGET).item(0);
				int targetTimestep = Integer.parseInt(targetTimestepElement
						.getTextContent());
				Element couplingPeriodElement = (Element) timestepElement
						.getElementsByTagName(Dom.COUPLING_PERIOD).item(0);
				String couplingPeriodOperation = couplingPeriodElement
						.getAttribute(Dom.Attribute.OPERATION);
				int couplingPeriod = Integer.parseInt(couplingPeriodElement
						.getTextContent());
				Element lagElement = (Element) timestepElement
						.getElementsByTagName(Dom.LAG).item(0);
				int lag = Integer.parseInt(lagElement.getTextContent());
				Timestep timestep = new Timestep(sourceTimestep,
						targetTimestep, couplingPeriod,
						couplingPeriodOperation, lag);

				// <interpolation_requirements>
				Element interpolationRequirementsElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.INTERPOLATION_REQUIREMENTS)
						.item(0);
				// TODO check if component_ref == [1,2]
				int interpolationDoneBy = Integer
						.parseInt(interpolationRequirementsElement
								.getAttribute(Dom.Attribute.INTERPOLATION_DONE_BY));

				// <interpolation>
				List<AbstractInterpolation> interpolations = new ArrayList<AbstractInterpolation>();
				NodeList interpolationNodes = interpolationRequirementsElement
						.getElementsByTagName(Dom.INTERPOLATION);
				for (int k = 0; k < interpolationNodes.getLength(); k++) {
					Element interpolationElement = (Element) interpolationNodes
							.item(k);
					String method = interpolationElement
							.getAttribute(Dom.Attribute.METHOD);

					List<String[]> attributes = new ArrayList<String[]>();
					NamedNodeMap attributeNodes = interpolationElement
							.getAttributes();
					int number = attributeNodes.getLength();
					// number = method + attributes
					if (number > 1) {
						// for all attributes
						for (int l = 0; l < number; l++) {
							Node attributeNode = attributeNodes.item(l);
							String attributeName = attributeNode.getNodeName();
							// skip "method"
							if (attributeName.equals(Dom.Attribute.METHOD))
								continue;
							String attributeValue = attributeNode
									.getTextContent();
							String[] attribute = new String[] { attributeName,
									attributeValue };
							attributes.add(attribute);
						}
					}

					AbstractInterpolation interpolation = InterpolationFactory
							.createInterpolation(method, attributes);
					interpolations.add(interpolation);
				}

				// <mask_value>
				Element maskValueElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.MASK_VALUE).item(0);
				Double maskValue = null;
				// mask_value is optional, so it can stay null
				if (maskValueElement != null) {
					maskValue = Double.parseDouble(maskValueElement
							.getTextContent());
				}

				// <debug_mode>
				Element debugModeElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.DEBUG_MODE).item(0);
				boolean atSourceBeforeInterpolation = Boolean
						.parseBoolean(debugModeElement
								.getAttribute(Dom.Attribute.AT_SOURCE_BEFORE_INTERPOLATION));
				boolean atSourceAfterInterpolation = Boolean
						.parseBoolean(debugModeElement
								.getAttribute(Dom.Attribute.AT_SOURCE_AFTER_INTERPOLATION));
				boolean atTarget = Boolean.parseBoolean(debugModeElement
						.getAttribute(Dom.Attribute.AT_TARGET));
				DebugMode debugMode = new DebugMode(
						atSourceBeforeInterpolation,
						atSourceAfterInterpolation, atTarget);

				// <enforce_write_restart>
				Element enforceWriteRestartElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.ENFORCE_WRITE_RESTART)
						.item(0);
				boolean enforceWriteRestart = Boolean
						.parseBoolean(enforceWriteRestartElement
								.getTextContent());

				TransientCouple transientCouple = new TransientCouple(
						transientId, sourceComponentRef,
						sourceTransientGridRef, targetTransientGridRef,
						timestep, interpolationDoneBy, interpolations,
						maskValue, debugMode, enforceWriteRestart);
				transientCouples.add(transientCouple);
			}

			Couple couple = new Couple(component1Id, component2Id,
					transientCouples);
			couples.put(LittleHelper.createCoupleId(component1Id, component2Id), 
					couple);
		}

		Coupling coupling = new Coupling(components, transients, grids, dates,
				timestepUnit, couples);
		return coupling;
	}

	public static void writeCouplingToFile(File destination, Model model) {

		if (destination == null) {
			ConsoleErrorHandler.error("File destination is null.");
			return;
		}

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
			// <components>, <transients>, <grids>, <dates>, <timestep_unit>,
			// <couples>
			Element componentsElement = doc.createElement(Dom.COMPONENTS);
			rootElement.appendChild(componentsElement);
			Element transientsElement = doc.createElement(Dom.TRANSIENTS);
			rootElement.appendChild(transientsElement);
			Element gridsElement = doc.createElement(Dom.GRIDS);
			rootElement.appendChild(gridsElement);
			Element datesElement = doc.createElement(Dom.DATES);
			rootElement.appendChild(datesElement);
			Element timestepUnitElement = doc.createElement(Dom.TIMESTEP_UNIT);
			rootElement.appendChild(timestepUnitElement);
			Element couplesElement = doc.createElement(Dom.COUPLES);
			rootElement.appendChild(couplesElement);

			// <component>
			String id1 = String.valueOf(model.getComponentId(Align.LEFT));
			String id2 = String.valueOf(model.getComponentId(Align.RIGHT));
			Element component1 = doc.createElement(Dom.COMPONENT);
			componentsElement.appendChild(component1);
			component1.setAttribute("id", String.valueOf(id1));
			Element component2 = doc.createElement(Dom.COMPONENT);
			componentsElement.appendChild(component2);
			component2.setAttribute("id", String.valueOf(id2));

			// <name>
			String name1 = model.getComponentName(Align.LEFT);
			String name2 = model.getComponentName(Align.RIGHT);
			Element name1Element = doc.createElement(Dom.NAME);
			name1Element.setTextContent(name1);
			component1.appendChild(name1Element);
			Element name2Element = doc.createElement(Dom.NAME);
			name2Element.setTextContent(name2);
			component2.appendChild(name2Element);

			// <model>
			String model1 = model.getComponentModel(Align.LEFT);
			String model2 = model.getComponentModel(Align.RIGHT);
			Element model1Element = doc.createElement(Dom.MODEL);
			model1Element.setTextContent(model1);
			component1.appendChild(model1Element);
			Element model2Element = doc.createElement(Dom.MODEL);
			model2Element.setTextContent(model2);
			component2.appendChild(model2Element);

			// <simulated>
			String simulated1 = model.getComponentSimulated(Align.LEFT);
			String simulated2 = model.getComponentSimulated(Align.RIGHT);
			Element simulated1Element = doc.createElement(Dom.SIMULATED);
			simulated1Element.setTextContent(simulated1);
			component1.appendChild(simulated1Element);
			Element simulated2Element = doc.createElement(Dom.SIMULATED);
			simulated2Element.setTextContent(simulated2);
			component2.appendChild(simulated2Element);

			// // <timestep>
			// // TODO this comes from the gui
			// Element timestep1 = doc.createElement(Dom.TIMESTEP);
			// timestep1.setTextContent(Dom.Default.TIMESTEP);
			// timestep1.setAttribute(Dom.Attribute.UNIT,
			// Dom.Default.TIMESTEP_ATTR_UNIT);
			// component1.appendChild(timestep1);
			// Element timestep2 = doc.createElement(Dom.TIMESTEP);
			// timestep2.setTextContent(Dom.Default.TIMESTEP);
			// timestep2.setAttribute(Dom.Attribute.UNIT,
			// Dom.Default.TIMESTEP_ATTR_UNIT);
			// component2.appendChild(timestep2);

			// <transients>
			Map<Integer, Transient> transients = model.getTransients();
			List<Integer> ids = new ArrayList<Integer>(transients.keySet());
			Collections.sort(ids);
			for (Integer id : ids) {
				Element transientElement = doc.createElement(Dom.TRANSIENT);
				transientElement.setAttribute(Dom.Attribute.ID, id.toString());
				transientElement.setAttribute(
						Dom.Attribute.TRANSIENT_STANDARD_NAME,
						transients.get(id).getTransientStandardName());
				transientsElement.appendChild(transientElement);
			}

			// <transients> in <component>
			Element transients1 = doc.createElement(Dom.TRANSIENTS);
			component1.appendChild(transients1);
			Element transients2 = doc.createElement(Dom.TRANSIENTS);
			component2.appendChild(transients2);
			Map<Integer, TransientGridRef> transientRefs1 = model
					.getComponentTransientGridRefs(Align.LEFT);
			Map<Integer, TransientGridRef> transientRefs2 = model
					.getComponentTransientGridRefs(Align.RIGHT);
			List<Integer> ids1 = new ArrayList<Integer>(transientRefs1.keySet());
			List<Integer> ids2 = new ArrayList<Integer>(transientRefs2.keySet());
			Collections.sort(ids1);
			Collections.sort(ids2);
			for (Integer id : ids1) {
				Element transientElement = doc.createElement(Dom.TRANSIENT);
				transientElement.setAttribute(Dom.Attribute.TRANSIENT_REF,
						String.valueOf(id));
				int usesGrid = transientRefs1.get(id).getGridRef();
				transientElement.setAttribute(Dom.Attribute.GRID_REF,
						String.valueOf(usesGrid));
				transients1.appendChild(transientElement);
			}
			for (Integer id : ids2) {
				Element transientElement = doc.createElement(Dom.TRANSIENT);
				transientElement.setAttribute(Dom.Attribute.TRANSIENT_REF,
						String.valueOf(id));
				int usesGrid = transientRefs2.get(id).getGridRef();
				transientElement.setAttribute(Dom.Attribute.GRID_REF,
						String.valueOf(usesGrid));
				transients2.appendChild(transientElement);
			}

			// <grid>
			Map<Integer, Grid> grids = model.getGrids();
			List<Integer> gridIds = new ArrayList<Integer>(grids.keySet());
			Collections.sort(gridIds);
			for (Integer id : gridIds) {
				Element gridElement = doc.createElement(Dom.GRID);
				gridElement.setAttribute(Dom.Attribute.ID, String.valueOf(id));
				String aliasName = grids.get(id).getAliasName();
				gridElement.setAttribute(Dom.Attribute.ALIAS_NAME, aliasName);
				gridsElement.appendChild(gridElement);
			}

			// <dates>
			// <timestep_unit>
			// TODO get from model

			// <couple>
			// for now, we only support one <couple> element
			Element coupleElement = doc.createElement(Dom.COUPLE);
			couplesElement.appendChild(coupleElement);
			// for now, component1 will be the left component, and vice versa
			// <component1>
			Element component1Element = doc.createElement(Dom.COMPONENT1);
			int component1Id = model.getComponentId(Align.LEFT);
			component1Element.setAttribute(Dom.Attribute.COMPONENT_ID,
					String.valueOf(component1Id));
			coupleElement.appendChild(component1Element);
			// <component2>
			Element component2Element = doc.createElement(Dom.COMPONENT2);
			int component2Id = model.getComponentId(Align.RIGHT);
			component2Element.setAttribute(Dom.Attribute.COMPONENT_ID,
					String.valueOf(component2Id));
			coupleElement.appendChild(component2Element);

			// TODO get data from GUI
			// <transient_couples>

			// write to xml file
			TransformerFactory transformerFactory = TransformerFactory
					.newInstance();
			Transformer transformer = transformerFactory.newTransformer();
			transformer.setOutputProperty(OutputKeys.INDENT, "yes");
			transformer.setOutputProperty(
					"{http://xml.apache.org/xslt}indent-amount", "3");
			DOMSource source = new DOMSource(doc);
			StreamResult result = new StreamResult(destination);
			transformer.transform(source, result);
			ConsoleErrorHandler.verbose("File saved to "
					+ destination.getPath());

		} catch (ParserConfigurationException e) {
			ConsoleErrorHandler.error(e.getMessage());
		} catch (TransformerConfigurationException e) {
			ConsoleErrorHandler.error(e.getMessage());
		} catch (TransformerException e) {
			ConsoleErrorHandler.error(e.getMessage());
		}
	}

	private void determineSchema() {
		String rootName = dom.getDocumentElement().getNodeName();
		if (rootName.equals(Dom.COUPLING)) {
			schema = Schema.COUPLING;
		} else if (rootName.equals(Dom.COMPONENT)) {
			schema = Schema.COMPONENT;
		} else {
			throw new Error(
					"Root element should either be 'coupling' or 'component' but is '"
							+ rootName + "'.");
		}
	}

}
