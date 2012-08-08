/**
 * 
 */
package xml;

import java.io.IOException;

import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.ParserConfigurationException;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.xml.sax.ErrorHandler;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

/**
 * @author teresa
 *
 */
public class XmlDomHandler {
	
	private Document dom;
	
	public XmlDomHandler(String filename) {
		parseXML(filename);
	}

	public void parseXML(String filename) {
		DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
		factory.setValidating(true);
		factory.setNamespaceAware(true);
		factory.setAttribute(
				"http://java.sun.com/xml/jaxp/properties/schemaLanguage", 
				"http://www.w3.org/2001/XMLSchema");
		try {
			DocumentBuilder builder = factory.newDocumentBuilder();
			builder.setErrorHandler(new SimpleErrorHandler());
			dom = builder.parse(filename);
		} catch (ParserConfigurationException e) {
			throw new Error(e); 
		} catch (SAXException e) {
			throw new Error(e); 
		} catch (IOException e) {
			throw new Error(e); 
		}
	}
	
	public Element getRootElement() {
		return dom.getDocumentElement();
	}

	// TODO make it write on Panel
	public class SimpleErrorHandler implements ErrorHandler {
		@Override
	    public void warning(SAXParseException e) throws SAXException {
	        System.out.println(e.getMessage());
	    }

		@Override
	    public void error(SAXParseException e) throws SAXException {
	        System.out.println(e.getMessage());
	    }

		@Override
	    public void fatalError(SAXParseException e) throws SAXException {
	        System.out.println(e.getMessage());
	    }
	}
	
}
