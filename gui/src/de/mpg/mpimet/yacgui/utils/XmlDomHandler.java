package de.mpg.mpimet.yacgui.utils;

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

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.xml.sax.SAXException;

import de.mpg.mpimet.yacgui.xml.Calendar;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;
import de.mpg.mpimet.yacgui.xml.Coupling;
import de.mpg.mpimet.yacgui.xml.Dates;
import de.mpg.mpimet.yacgui.xml.DebugMode;
import de.mpg.mpimet.yacgui.xml.Dom;
import de.mpg.mpimet.yacgui.xml.Dom.Attribute;
import de.mpg.mpimet.yacgui.xml.Grid;
import de.mpg.mpimet.yacgui.xml.Timestep;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.Transient;
import de.mpg.mpimet.yacgui.xml.TransientCouple;
import de.mpg.mpimet.yacgui.xml.TransientGridRef;
import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.InterpolationFactory;

public class XmlDomHandler {
	
	private static final String JAXP_SCHEMA_LANGUAGE = "http://java.sun.com/xml/jaxp/properties/schemaLanguage";
	private static final String W3C_XML_SCHEMA = "http://www.w3.org/2001/XMLSchema";
	private static final String JAXP_SCHEMA_SOURCE = "http://java.sun.com/xml/jaxp/properties/schemaSource";
	
	private static final String componentSchema = "res/xsd/component.xsd";
	private static final String couplingSchema = "res/xsd/coupling.xsd";
	
	/**
	 * Dom can either satisfy coupling.xsd or component.xsd.
	 */
	public enum XmlType {
		COUPLING, COMPONENT
	}

	protected Document document;
	protected XmlType xmlType;
	
	/**
	 * @param filename	Path to xml file to be parsed
	 * @throws XmlDomHandlerException if file is malformed (does not validate)
	 */
	public XmlDomHandler(String filename, XmlType type) throws XmlDomHandlerException {
		parseXml(filename, type);
	}

	/**
	 * TODO: error handling: print on console, not closing GUI
	 * TODO: error handling: allow different exceptions, not error
	 * 
	 * @param filename
	 * @throws XmlDomHandlerException 
	 */
	public void parseXml(String filename, XmlType type) throws XmlDomHandlerException {
		DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
		
		if (type != null) {

			factory.setValidating(true);
			factory.setNamespaceAware(true);
			factory.setAttribute(JAXP_SCHEMA_LANGUAGE, W3C_XML_SCHEMA);
			
			switch (type) {
			case COMPONENT:
				factory.setAttribute(JAXP_SCHEMA_SOURCE, new File(componentSchema));
				break;
			case COUPLING:
				factory.setAttribute(JAXP_SCHEMA_SOURCE, new File(couplingSchema));
				break;
			default:
				break;
			}
		}
			
		try {
			DocumentBuilder builder = factory.newDocumentBuilder();
			builder.setErrorHandler(new ConsoleErrorHandler());
			document = builder.parse(filename);
			determineSchema();
		} catch (ParserConfigurationException e) {
			ConsoleErrorHandler.error(e.getMessage());
			throw new XmlDomHandlerException(e.getMessage());
		} catch (SAXException e) {
			ConsoleErrorHandler.error(e.getMessage());
			throw new XmlDomHandlerException(e.getMessage());
		} catch (IOException e) {
			ConsoleErrorHandler.error(e.getMessage());
			throw new XmlDomHandlerException(e.getMessage());
		}
	}

	/**
	 * Creates a {@link Component} from this XmlDomHandler's {@link Document} 
	 * that validates against component.xsd.
	 * 
	 * @return built Component
	 * @throws XmlDomHandlerException if DOM does not validate to 
	 * component.xsd
	 */
	public Component buildComponent() throws XmlDomHandlerException {
		if (xmlType != XmlType.COMPONENT) {
			String message = "DOM does not hold xml validating to component.xsd.";
			ConsoleErrorHandler.error(message);
			throw new XmlDomHandlerException(message);
		}

		// <id>
		NodeList ids = document.getElementsByTagName(Dom.ID);
		int id = Integer.parseInt(ids.item(0).getTextContent());

		// <name>
		NodeList names = document.getElementsByTagName(Dom.NAME);
		String name = names.item(0).getTextContent();

		// <model>
		NodeList models = document.getElementsByTagName(Dom.MODEL);
		String model = models.item(0).getTextContent();

		// <simulated>
		NodeList simulateds = document.getElementsByTagName(Dom.SIMULATED);
		String simulated = simulateds.item(0).getTextContent();

		// <transient_grid_refs>
		Map<Integer, TransientGridRef> transientGridRefs = new HashMap<Integer, TransientGridRef>();
		NodeList transientRefNodes = document.getElementsByTagName(Dom.TRANSIENT_GRID_REF);
		for (int i = 0; i < transientRefNodes.getLength(); i++) {
			Element transientRefElement = (Element) transientRefNodes.item(i);
			int tr_id = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.ID));
			int idRef = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.TRANSIENT_REF));
			int usesGrid = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.GRID_REF));
			int collectionSize = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.COLLECTION_SIZE));
			TransientGridRef transientGridRef = new TransientGridRef(tr_id, idRef, usesGrid, collectionSize);
			transientGridRefs.put(tr_id, transientGridRef);
		}

		// <transients>
		Map<Integer, Transient> transients = new HashMap<Integer, Transient>();
		NodeList transientNodes = document.getElementsByTagName(Dom.TRANSIENT);
		for (int i = 0; i < transientNodes.getLength(); i++) {
			Element transientElement = (Element) transientNodes.item(i);
			int transientId = Integer.parseInt(transientElement.getAttribute(Dom.Attribute.ID));
			String standardNameAttribute = transientElement.getAttribute(Dom.Attribute.TRANSIENT_STANDARD_NAME);
			Transient newTransient = new Transient(transientId, standardNameAttribute);
			transients.put(transientId, newTransient);
		}

		// <grids>
		Map<Integer, Grid> grids = new HashMap<Integer, Grid>();
		NodeList gridNodes = document.getElementsByTagName(Dom.GRID);
		for (int i = 0; i < gridNodes.getLength(); i++) {
			Element gridElement = (Element) gridNodes.item(i);
			int gridId = Integer.parseInt(gridElement.getAttribute(Dom.Attribute.ID));
			String aliasName = gridElement.getAttribute(Dom.Attribute.ALIAS_NAME);
			Grid grid = new Grid(gridId, aliasName);
			grids.put(gridId, grid);
		}

		Component component = new Component(id, name, model, simulated, transientGridRefs, 
				transients, grids);
		return component;
	}

	/**
	 * Creates {@link Coupling} from this XmlDomHandler's {@link Document} that 
	 * validates against coupling.xsd.
	 * 
	 * @return built Coupling
	 * @throws XmlDomHandlerException if DOM does not validate against 
	 * coupling.xml
	 */
	public Coupling buildCoupling() throws XmlDomHandlerException {
		if (xmlType != XmlType.COUPLING) {
			String message = "DOM does not hold xml validating to coupling.xsd.";
			ConsoleErrorHandler.error(message);
			throw new XmlDomHandlerException(message);
		}
		
		// <redirect properties>
		Element redirectElement = (Element) document.getElementsByTagName(Dom.REDIRECT).item(0);
		boolean stdoutRedirect = false;
		boolean rootRedirect = false;
		
		if (redirectElement != null) {
			stdoutRedirect = Boolean.parseBoolean(redirectElement.getAttribute(Attribute.REDIRECT_STDOUT));
			rootRedirect = Boolean.parseBoolean(redirectElement.getAttribute(Attribute.REDIRECT_OF_ROOT));
		}
		
		// <components>
		NodeList componentNodes = document.getElementsByTagName(Dom.COMPONENT);
		Map<Integer, Component> components = new HashMap<Integer, Component>();
		for (int i = 0; i < componentNodes.getLength(); i++) {
			Element componentElement = (Element) componentNodes.item(i);

			// id="..."
			int id = Integer.parseInt(componentElement.getAttribute(Dom.Attribute.ID));

			// <name>
			String name = componentElement.getElementsByTagName(Dom.NAME).item(0).getTextContent();

			// <model>
			String model = componentElement.getElementsByTagName(Dom.MODEL).item(0).getTextContent();

			// <simulated>   //FIXME: 0 - magic number?
			String simulated = componentElement.getElementsByTagName(Dom.SIMULATED).item(0)
					.getTextContent();

			//FIXME: copy-paste of reading "transient_grid_refs": here and buildComponent(); 
			
			// <transient_grid_refs>
			NodeList transientNodes = componentElement.getElementsByTagName(Dom.TRANSIENT_GRID_REF);
			Map<Integer, TransientGridRef> transientGridRefs = new HashMap<Integer, TransientGridRef>();
			for (int j = 0; j < transientNodes.getLength(); j++) {
				Element transientRefElement = (Element) transientNodes.item(j);
				int tr_id = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.ID));
				int transientRef = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.TRANSIENT_REF));
				int gridRef = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.GRID_REF));
				int collectionSize = Integer.parseInt(transientRefElement.getAttribute(Dom.Attribute.COLLECTION_SIZE));
				TransientGridRef transientGridRef = new TransientGridRef(tr_id, transientRef, gridRef, collectionSize);
				transientGridRefs.put(tr_id, transientGridRef);
			}

			Component component = new Component(id, name, model, simulated, transientGridRefs);
			components.put(id, component);
		}

		// <transients>
		NodeList transientsElements = document.getElementsByTagName(Dom.TRANSIENTS);
		Element transientsElement = null;
		for (int i = 0; i < transientsElements.getLength(); i++) {
			Element candidate = (Element) transientsElements.item(i);
			// let's only take those in <coupling>, not those in <component>
			if (candidate.getParentNode().getNodeName().equals(Dom.COUPLING)) {
				transientsElement = candidate;
			}
		}
		NodeList transientNodes = transientsElement.getElementsByTagName(Dom.TRANSIENT);
		Map<Integer, Transient> transients = new HashMap<Integer, Transient>();
		for (int i = 0; i < transientNodes.getLength(); i++) {
			Element transientElement = (Element) transientNodes.item(i);
			int id = Integer.parseInt(transientElement.getAttribute(Dom.Attribute.ID));
			String transientStandardName = transientElement.getAttribute(Dom.Attribute.TRANSIENT_STANDARD_NAME);
			Transient transient_ = new Transient(id, transientStandardName);
			transients.put(id, transient_);
		}

		// <grids>
		Element gridsElement = (Element) document.getElementsByTagName(Dom.GRIDS).item(0);
		NodeList gridNodes = gridsElement.getElementsByTagName(Dom.GRID);
		Map<Integer, Grid> grids = new HashMap<Integer, Grid>();
		for (int i = 0; i < gridNodes.getLength(); i++) {
			Element gridElement = (Element) gridNodes.item(i);
			int id = Integer.parseInt(gridElement.getAttribute(Dom.Attribute.ID));
			String aliasName = gridElement.getAttribute(Dom.Attribute.ALIAS_NAME);
			Grid grid = new Grid(id, aliasName);
			grids.put(id, grid);
		}

		// <dates>
		Element datesElement = (Element) document.getElementsByTagName(Dom.DATES).item(0);
		Element startDateElement = (Element) datesElement.getElementsByTagName(Dom.START_DATE).item(0);
		String startDate = startDateElement.getTextContent();
		Element endDateElement = (Element) datesElement.getElementsByTagName(Dom.END_DATE).item(0);
		String endDate = endDateElement.getTextContent();
		Element calendarElement = (Element) datesElement.getElementsByTagName(Dom.CALENDAR).item(0);
		Calendar calendar = Calendar.objectFromString(calendarElement.getTextContent());
		Dates dates = new Dates(startDate, endDate, calendar);

		// <timestep_unit>
		Element timestepUnitElement = (Element) document.getElementsByTagName(Dom.TIMESTEP_UNIT).item(0);
		String timestepUnitValue = timestepUnitElement.getTextContent();
		TimestepUnit timestepUnit = TimestepUnit.objectFromString(timestepUnitValue);

		// <couples>
		Element couplesElement = (Element) document.getElementsByTagName(Dom.COUPLES).item(0);
		NodeList coupleNodes = couplesElement.getElementsByTagName(Dom.COUPLE);
		Map<String, Couple> couples = new HashMap<String, Couple>();
		for (int i = 0; i < coupleNodes.getLength(); i++) {
			Element coupleElement = (Element) coupleNodes.item(i);

			// <component1>
			Element component1Element = (Element) coupleElement.getElementsByTagName(Dom.COMPONENT1).item(0);
			int component1Id = Integer.parseInt(component1Element.getAttribute(Dom.Attribute.COMPONENT_ID));

			// <component2>
			Element component2Element = (Element) coupleElement.getElementsByTagName(Dom.COMPONENT2).item(0);
			int component2Id = Integer.parseInt(component2Element.getAttribute(Dom.Attribute.COMPONENT_ID));

			// <transient_couple>
			List<TransientCouple> transientCouples = new ArrayList<TransientCouple>();
			NodeList transientCoupleNodes = coupleElement.getElementsByTagName(Dom.TRANSIENT_COUPLE);
			for (int j = 0; j < transientCoupleNodes.getLength(); j++) {
				Element transientCoupleElement = (Element) transientCoupleNodes.item(j);
				int transientId = Integer.parseInt(transientCoupleElement.getAttribute(Dom.Attribute.TRANSIENT_ID));

				// <source>
				Element sourceElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.SOURCE).item(0);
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
				Element sourceTimeLagElement = (Element) timestepElement
						.getElementsByTagName(Dom.SOURCE_TIMELAG).item(0);
				Element targetTimeLagElement = (Element) timestepElement
						.getElementsByTagName(Dom.TARGET_TIMELAG).item(0);
				int sourceTimeLag = Integer.parseInt(sourceTimeLagElement.getTextContent());
				int targetTimeLag = Integer.parseInt(targetTimeLagElement.getTextContent());
				Timestep timestep = new Timestep(sourceTimestep,
						targetTimestep, couplingPeriod,
						couplingPeriodOperation, sourceTimeLag, targetTimeLag);

				// <interpolation_requirements>
				Element interpolationRequirementsElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.INTERPOLATION_REQUIREMENTS).item(0);
				boolean useSourceMask = Boolean.parseBoolean(interpolationRequirementsElement
						.getAttribute(Dom.Attribute.USE_SOURCE_MASK));
				boolean useTargetMask = Boolean.parseBoolean(interpolationRequirementsElement
						.getAttribute(Dom.Attribute.USE_TARGET_MASK));

				// <interpolation>
				List<Interpolation> interpolations = new ArrayList<Interpolation>();
				NodeList interpolationNodes = interpolationRequirementsElement
						.getElementsByTagName(Dom.INTERPOLATION);
				for (int k = 0; k < interpolationNodes.getLength(); k++) {
					Element interpolationElement = (Element) interpolationNodes.item(k);
					String method = interpolationElement.getAttribute(Dom.Attribute.METHOD);

					List<String[]> attributes = new ArrayList<String[]>();
					NamedNodeMap attributeNodes = interpolationElement.getAttributes();
					int number = attributeNodes.getLength();
					// number = method + attributes
					if (number > 1) {
						// for all attributes
						for (int l = 0; l < number; l++) {
							Node attributeNode = attributeNodes.item(l);
							String attributeName = attributeNode.getNodeName();
							// skip "method"
							if (attributeName.equals(Dom.Attribute.METHOD)) {
								continue;
							}
							String attributeValue = attributeNode.getTextContent();
							String[] attribute = new String[] {attributeName, attributeValue};
							attributes.add(attribute);
						}
					}

					Interpolation interpolation = InterpolationFactory.createInterpolation(method, attributes);
					interpolations.add(interpolation);
				}

				// <mask_value>
				Element maskValueElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.MASK_VALUE).item(0);
				Double maskValue = null;
				// mask_value is optional, so it can stay null
				if (maskValueElement != null) {
					maskValue = Double.parseDouble(maskValueElement.getTextContent());
				}

				// <debug_mode>
				Element debugModeElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.DEBUG_MODE).item(0);
				boolean atSourceBeforeInterpolation = Boolean.parseBoolean(debugModeElement
								.getAttribute(Dom.Attribute.AT_SOURCE_BEFORE_INTERPOLATION));
				boolean atSourceAfterInterpolation = Boolean.parseBoolean(debugModeElement
								.getAttribute(Dom.Attribute.AT_SOURCE_AFTER_INTERPOLATION));
				boolean atTarget = Boolean.parseBoolean(debugModeElement
						.getAttribute(Dom.Attribute.AT_TARGET));
				DebugMode debugMode = new DebugMode(atSourceBeforeInterpolation,
						atSourceAfterInterpolation, atTarget);

				// <enforce_write_restart>
				Element enforceWriteRestartElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.ENFORCE_WRITE_RESTART).item(0);
				boolean enforceWriteRestart = Boolean.parseBoolean(enforceWriteRestartElement
								.getTextContent());
				
				//<enforce_write_weight_file>
				Element enforceWriteWeightFileElement = (Element) transientCoupleElement
						.getElementsByTagName(Dom.ENFORCE_WRITE_WEIGHT_FILE).item(0);
				boolean enforceWriteWeightFile = Boolean.parseBoolean(enforceWriteWeightFileElement
						.getTextContent());
				String weightFilename = enforceWriteWeightFileElement.getAttribute(Dom.Attribute.FILENAME);

				TransientCouple transientCouple = new TransientCouple(transientId, sourceComponentRef, sourceTransientGridRef, 
						targetTransientGridRef, timestep, useSourceMask, useTargetMask, interpolations,
						maskValue, debugMode, enforceWriteRestart, enforceWriteWeightFile, weightFilename);
				transientCouples.add(transientCouple);
			}

			Couple couple = new Couple(component1Id, component2Id, transientCouples);
			couples.put(Helper.createCoupleId(component1Id, component2Id), couple);
		}
		
		Coupling coupling = new Coupling(stdoutRedirect, rootRedirect, components, transients, grids, dates, timestepUnit, couples);
		return coupling;
	}

	/**
	 * Writes given {@link Coupling} to given File, producing an xml file that 
	 * validates against coupling.xsd.
	 * 
	 * @param destination	the File to write to, must not be null
	 * @param coupling		the Coupling to write to File
	 * @throws XmlDomHandlerException if destination is null
	 */
	public static void writeCouplingToFile(File destination, Coupling coupling)
			throws XmlDomHandlerException {

		if (destination == null) {
			String message = "File destination is null.";
			ConsoleErrorHandler.error(message);
			throw new XmlDomHandlerException(message);
		}

		try {
			// instances for building the xml document
			DocumentBuilderFactory docFactory = DocumentBuilderFactory.newInstance();
			DocumentBuilder docBuilder = docFactory.newDocumentBuilder();

			// building the tree
			// root element: <coupling>
			Document doc = docBuilder.newDocument();
			Element rootElement = doc.createElement(Dom.COUPLING);
			doc.appendChild(rootElement);
			rootElement.setAttribute(Dom.Attribute.XMLNS, Dom.Value.XMLNS);
			rootElement.setAttribute(Dom.Attribute.XMLNS_XSI, Dom.Value.XMLNS_XSI);
			rootElement.setAttribute(Dom.Attribute.XSI_SCHEMALOCATION, Dom.Value.XSI_SCHEMALOCATION);
			
			// first level elements:
			// <redirect>, <components>, <transients>, <grids>, <dates>, <timestep_unit>,
			// <couples>
			Element redirectElement = doc.createElement(Dom.REDIRECT);
			rootElement.appendChild(redirectElement);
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

			//redirect
			redirectElement.setAttribute(Dom.Attribute.REDIRECT_STDOUT, String.valueOf(coupling.isStdoutRedirect()));
			redirectElement.setAttribute(Dom.Attribute.REDIRECT_OF_ROOT, String.valueOf(coupling.isRootRedirect()));
			
			// <component>
			List<Component> components = new ArrayList<Component>(coupling.getComponents().values());
			Helper.sortByComponentId(components);
			for (Component component : components) {
				Element componentElement = doc.createElement(Dom.COMPONENT);
				componentsElement.appendChild(componentElement);
				
				// <id>
				int id = component.getId();
				componentElement.setAttribute(Dom.Attribute.ID, String.valueOf(id));
				
				// <name>
				String name = component.getName();
				Element nameElement = doc.createElement(Dom.NAME);
				nameElement.setTextContent(name);
				componentElement.appendChild(nameElement);
				
				// <model>
				String model = component.getModel();
				Element modelElement = doc.createElement(Dom.MODEL);
				modelElement.setTextContent(model);
				componentElement.appendChild(modelElement);
				
				// <simulated>
				String simulated = component.getSimulated();
				Element simulatedElement = doc.createElement(Dom.SIMULATED);
				simulatedElement.setTextContent(simulated);
				componentElement.appendChild(simulatedElement);
				
				// <transient_grid_refs>
				Element transientGridRefsElement = doc.createElement(Dom.TRANSIENT_GRID_REFS);
				componentElement.appendChild(transientGridRefsElement);
				
				Map<Integer, TransientGridRef> transientGridRefs = component.getTransientGridRefs();
				List<TransientGridRef> transientGridRefList = new ArrayList<TransientGridRef>(
						transientGridRefs.values());
				Helper.sortByTransientRef(transientGridRefList);
				
				for (TransientGridRef transientGridRef : transientGridRefList) {
					Element transientGridRefElement = doc.createElement(Dom.TRANSIENT_GRID_REF);
					transientGridRefsElement.appendChild(transientGridRefElement);
					
					int tgrId = transientGridRef.getId();
					transientGridRefElement.setAttribute(Dom.Attribute.ID, String.valueOf(tgrId));
					
					int transientRef = transientGridRef.getTransientRef();
					transientGridRefElement.setAttribute(Dom.Attribute.TRANSIENT_REF,
							String.valueOf(transientRef));
					
					int gridRef = transientGridRef.getGridRef();
					transientGridRefElement.setAttribute(Dom.Attribute.GRID_REF, String.valueOf(gridRef));
					
					int collectionSize = transientGridRef.getCollectionSize();
					transientGridRefElement.setAttribute(Dom.Attribute.COLLECTION_SIZE, String.valueOf(collectionSize));
				}
			}

			// <transients>
			Map<Integer, Transient> transients = coupling.getTransients();
			List<Integer> ids = new ArrayList<Integer>(transients.keySet());
			Collections.sort(ids);
			for (Integer id : ids) {
				Element transientElement = doc.createElement(Dom.TRANSIENT);
				transientElement.setAttribute(Dom.Attribute.ID, String.valueOf(id));
				transientElement.setAttribute(Dom.Attribute.TRANSIENT_STANDARD_NAME,
						transients.get(id).getTransientStandardName());
				transientsElement.appendChild(transientElement);
			}

			// <grid>
			Map<Integer, Grid> grids = coupling.getGrids();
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
			Dates dates = coupling.getDates();
			Element startDateElement = doc.createElement(Dom.START_DATE);
			startDateElement.setTextContent(dates.getStartDate());
			datesElement.appendChild(startDateElement);
			Element endDateElement = doc.createElement(Dom.END_DATE);
			endDateElement.setTextContent(dates.getEndDate());
			datesElement.appendChild(endDateElement);
			Element calendarElement = doc.createElement(Dom.CALENDAR);
			calendarElement.setTextContent(String.valueOf(dates.getCalendar()));
			datesElement.appendChild(calendarElement);
			
			// <timestep_unit>
			String timestepUnit = coupling.getTimestepUnit().toString();
			timestepUnitElement.setTextContent(timestepUnit);

			// <couples>
			Map<String, Couple> couples = coupling.getCouples();
			List<String> coupleIds = new ArrayList<String>(couples.keySet());
			Collections.sort(coupleIds);
			for (String coupleId : coupleIds) {
				Couple couple = couples.get(coupleId);
				
				// <couple>
				Element coupleElement = doc.createElement(Dom.COUPLE);
				couplesElement.appendChild(coupleElement);
				
				// <component1>
				int component1Id = couple.getComponent1Id();
				Element component1Element = doc.createElement(Dom.COMPONENT1);
				component1Element.setAttribute(Dom.Attribute.COMPONENT_ID, String.valueOf(component1Id));
				coupleElement.appendChild(component1Element);
				
				// <component2>
				int component2Id = couple.getComponent2Id();
				Element component2Element = doc.createElement(Dom.COMPONENT2);
				component2Element.setAttribute(Dom.Attribute.COMPONENT_ID, String.valueOf(component2Id));
				coupleElement.appendChild(component2Element);
				
				// <transient_couple>
				for (TransientCouple transientCouple : couple.getTransientCouples()) {
					Element transientCoupleElement = doc.createElement(Dom.TRANSIENT_COUPLE);
					int transientId = transientCouple.getTransientId();
					transientCoupleElement.setAttribute(Dom.Attribute.TRANSIENT_ID,
							String.valueOf(transientId));
					
					// <source>
					Element sourceElement = doc.createElement(Dom.SOURCE);
					int sourceComponentRef = transientCouple.getSourceComponentRef();
					int sourceTransientGridRef = transientCouple.getSourceTransientGridRefId();
					sourceElement.setAttribute(Dom.Attribute.COMPONENT_REF,String.valueOf(sourceComponentRef));
					sourceElement.setAttribute(Dom.Attribute.TRANSIENT_GRID_REF,
							String.valueOf(sourceTransientGridRef));
					transientCoupleElement.appendChild(sourceElement);
					
					// <target>
					Element targetElement = doc.createElement(Dom.TARGET);
					int targetTransientGridRef = transientCouple.getTargetTransientGridRefIf();
					targetElement.setAttribute(Dom.Attribute.TRANSIENT_GRID_REF,
							String.valueOf(targetTransientGridRef));
					transientCoupleElement.appendChild(targetElement);
					
					// <timestep>
					Timestep timestep = transientCouple.getTimestep();
					Element timestepElement = doc.createElement(Dom.TIMESTEP);
					transientCoupleElement.appendChild(timestepElement);
					Element timestepSourceElement = doc.createElement(Dom.SOURCE);
					String sourceValue = String.valueOf(timestep.getSource());
					timestepSourceElement.setTextContent(sourceValue);
					timestepElement.appendChild(timestepSourceElement);
					Element timestepTargetElement = doc.createElement(Dom.TARGET);
					String targetValue = String.valueOf(timestep.getTarget());
					timestepTargetElement.setTextContent(targetValue);
					timestepElement.appendChild(timestepTargetElement);
					Element couplingPeriodElement = doc.createElement(Dom.COUPLING_PERIOD);
					String operation = timestep.getCouplingOperation().toString();
					couplingPeriodElement.setAttribute(Dom.Attribute.OPERATION,operation);
					int couplingPeriod = timestep.getCouplingPeriod();
					couplingPeriodElement.setTextContent(String.valueOf(couplingPeriod));
					timestepElement.appendChild(couplingPeriodElement);

					Element sourceTimeLagElement = doc.createElement(Dom.SOURCE_TIMELAG);
					int sourceTimeLag = timestep.getSourceTimeLag();
					sourceTimeLagElement.setTextContent(String.valueOf(sourceTimeLag));
					timestepElement.appendChild(sourceTimeLagElement);

					Element targetTimeLagElement = doc.createElement(Dom.TARGET_TIMELAG);
					int targetTimeLag = timestep.getTargetTimeLag();
					targetTimeLagElement.setTextContent(String.valueOf(targetTimeLag));
					timestepElement.appendChild(targetTimeLagElement);
					
					// <interpolation_requirements>
					Element interpolationRequirementsElement = doc.createElement(Dom.INTERPOLATION_REQUIREMENTS);
					transientCoupleElement.appendChild(interpolationRequirementsElement);
					
					interpolationRequirementsElement.setAttribute(Dom.Attribute.USE_SOURCE_MASK,
							String.valueOf(transientCouple.getUseSourceMask()));
					interpolationRequirementsElement.setAttribute(Dom.Attribute.USE_TARGET_MASK,
							String.valueOf(transientCouple.getUseTargetMask()));
					
					List<Interpolation> interpolations = transientCouple.getInterpolations();
					
					for (Interpolation interpolation : interpolations) {
						
						if (interpolation == null) { //FIXME: hot fix, figure out why it comes with null-interpolation
							continue;
						}
						
						Element interpolationElement = doc.createElement(Dom.INTERPOLATION);
						interpolationRequirementsElement.appendChild(interpolationElement);
						String method = interpolation.getMethod().getName();
						interpolationElement.setAttribute(Dom.Attribute.METHOD, method);
						
						for (int i = 0; i < interpolation.getAttributesNumber(); i++) {
							String name = interpolation.getAttributeName(i);
							String value = interpolation.getAttributeValue(i);
							interpolationElement.setAttribute(name, value);
						}
					}
					
					// <mask_value> (optional)
					if (transientCouple.getMaskValue() != null) {
						Element maskValueElement = doc.createElement(Dom.MASK_VALUE);
						maskValueElement.setTextContent(String.valueOf(transientCouple.getMaskValue()));
						transientCoupleElement.appendChild(maskValueElement);
					}
					
					// <debug_mode>
					Element debugModeElement = doc.createElement(Dom.DEBUG_MODE);
					transientCoupleElement.appendChild(debugModeElement);
					DebugMode debugMode = transientCouple.getDebugMode();
					boolean atSourceBeforeInterpolation = debugMode.isAtSourceBeforeInterpolation();
					boolean atSourceAfterInterpolation = debugMode.isAtSourceAfterInterpolation();
					boolean atTarget = debugMode.isAtTarget();
					debugModeElement.setAttribute(Dom.Attribute.AT_SOURCE_BEFORE_INTERPOLATION,
							String.valueOf(atSourceBeforeInterpolation));
					debugModeElement.setAttribute(Dom.Attribute.AT_SOURCE_AFTER_INTERPOLATION,
							String.valueOf(atSourceAfterInterpolation));
					debugModeElement.setAttribute(Dom.Attribute.AT_TARGET, String.valueOf(atTarget));
					
					// <enforce_write_restart>
					Element enforceWriteRestartElement = doc.createElement(Dom.ENFORCE_WRITE_RESTART);
					transientCoupleElement.appendChild(enforceWriteRestartElement);
					boolean enforceWriteRestart = transientCouple.isEnforceWriteRestart();
					enforceWriteRestartElement.setTextContent(String.valueOf(enforceWriteRestart));
					
					//<enforce_write_weight_file>
					Element enforceWriteWeightFileElement = doc.createElement(Dom.ENFORCE_WRITE_WEIGHT_FILE);
					boolean enforceWriteWeightFile = transientCouple.isEnforceWriteWeightFile();
					enforceWriteWeightFileElement.setTextContent(String.valueOf(enforceWriteWeightFile));
					enforceWriteWeightFileElement.setAttribute(Dom.Attribute.FILENAME, transientCouple.getWeightFilename());
					transientCoupleElement.appendChild(enforceWriteWeightFileElement);

					coupleElement.appendChild(transientCoupleElement);
				}
			}
			
			// write to xml file
			TransformerFactory transformerFactory = TransformerFactory.newInstance();
			Transformer transformer = transformerFactory.newTransformer();
			transformer.setOutputProperty(OutputKeys.INDENT, "yes");
			transformer.setOutputProperty("{http://xml.apache.org/xslt}indent-amount", "3");
			
			DOMSource source = new DOMSource(doc);
			StreamResult result = new StreamResult(destination);
			transformer.transform(source, result);
			ConsoleErrorHandler.verbose("File saved to " + destination.getPath());

		} catch (ParserConfigurationException e) {
			ConsoleErrorHandler.error(e.getMessage());
		} catch (TransformerConfigurationException e) {
			ConsoleErrorHandler.error(e.getMessage());
		} catch (TransformerException e) {
			ConsoleErrorHandler.error(e.getMessage());
		}
	}

	/**
	 * Checks whether this XmlDomHandler's {@link Document} is of type 
	 * {@link XmlType#COUPLING} or {@link XmlType#COMPONENT}, and assigns private 
	 * member {@link #xmlType} to it.
	 * 
	 * @throws XmlDomHandlerException if Document is neither of type 
	 * {@link XmlType#COMPONENT} nor of type {@link XmlType#COMPONENT}
	 */
	private void determineSchema() throws XmlDomHandlerException {
		String rootName = document.getDocumentElement().getNodeName();
		if (rootName.equals(Dom.COUPLING)) {
			xmlType = XmlType.COUPLING;
		} else if (rootName.equals(Dom.COMPONENT)) {
			xmlType = XmlType.COMPONENT;
		} else {
			String message = "Root element should either be 'coupling' or " +
					"'component' but is '" + rootName + "'.";
			ConsoleErrorHandler.error(message);
			throw new XmlDomHandlerException(message);
		}
	}
}
