/**
 * 
 */
package xml;

import java.io.IOException;
import java.util.HashMap;
import java.util.Map;

import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.ParserConfigurationException;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NodeList;
import org.xml.sax.ErrorHandler;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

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
		NodeList ids = dom.getElementsByTagName(Dom.Attribute.ID);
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
	
	public Coupling buildCoupling() {
		Coupling coupling = new Coupling();
		
		// TODO
		return new Coupling();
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
