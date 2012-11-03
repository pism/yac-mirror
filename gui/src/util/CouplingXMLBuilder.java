package util;

import java.io.File;

import gui.ComponentPanel;

import javax.swing.JFileChooser;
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

import xml.Component;
import xml.Dom;

public class CouplingXMLBuilder {

	public static void saveCurrentCoupling(ComponentPanel leftComponent,
			ComponentPanel rightComponent, File destination) {
		
		// test if components have been loaded
		if (leftComponent == null) {
			// TODO little popup with info
			return;
		} else if (rightComponent == null) {
			// TODO little popup with info
			return;
		}
		
		// test if destination file exists
		if (destination == null) {
			JFileChooser fileChooser = new JFileChooser();
			if (fileChooser.showSaveDialog(leftComponent) == JFileChooser.
					APPROVE_OPTION) {
				// TODO save as .xml
				destination = fileChooser.getSelectedFile();
			}
		}
		
		try {
			DocumentBuilderFactory docFactory = DocumentBuilderFactory
					.newInstance();
			DocumentBuilder docBuilder = docFactory.newDocumentBuilder();

			// building the tree
			Document doc = docBuilder.newDocument();
			Element rootElement = doc.createElement(Dom.COUPLING);
			doc.appendChild(rootElement);
			
			Element component1 = doc.createElement(Dom.COMPONENT);
			rootElement.appendChild(component1);
			
			Element component2 = doc.createElement(Dom.COMPONENT);
			rootElement.appendChild(component2);
			
			component1.setAttribute("id", "1");
			component2.setAttribute("id", "2");
			
			Component component1Model = leftComponent.getComponentModel();
			Component component2Model = rightComponent.getComponentModel();
			
			Element name1 = doc.createElement(Dom.NAME);
			name1.setTextContent(component1Model.getName());
			component1.appendChild(name1);
			Element name2 = doc.createElement(Dom.NAME);
			name2.setTextContent(component2Model.getName());
			component2.appendChild(name2);
			
			Element model1 = doc.createElement(Dom.MODEL);
			model1.setTextContent(component1Model.getModel());
			component1.appendChild(model1);
			Element model2 = doc.createElement(Dom.MODEL);
			model2.setTextContent(component2Model.getModel());
			component2.appendChild(model2);
			
			Element simulated1 = doc.createElement(Dom.SIMULATED);
			simulated1.setTextContent(component1Model.getSimulated());
			component1.appendChild(simulated1);
			Element simulated2 = doc.createElement(Dom.SIMULATED);
			simulated2.setTextContent(component2Model.getSimulated());
			component2.appendChild(simulated2);
			
			// TODO this comes from the gui?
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
			
			

			// write to xml file
			TransformerFactory transformerFactory = TransformerFactory
					.newInstance();
			Transformer transformer = transformerFactory.newTransformer();
			// TODO better way to do line breaks and indentation?
			transformer.setOutputProperty(OutputKeys.INDENT, "yes");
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
	
}
