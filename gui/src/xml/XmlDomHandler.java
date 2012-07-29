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
import org.xml.sax.SAXException;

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
		try {
			DocumentBuilder builder = factory.newDocumentBuilder();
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
}
