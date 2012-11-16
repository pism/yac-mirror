/**
 * @file CouplingXMLBuilder.java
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

import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import gui.ComponentPanel;

import javax.swing.JFileChooser;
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
			// instances for building the xml document
			DocumentBuilderFactory docFactory = DocumentBuilderFactory
					.newInstance();
			DocumentBuilder docBuilder = docFactory.newDocumentBuilder();
			
			// models holding the components' data
			Component component1Model = leftComponent.getComponentModel();
			Component component2Model = rightComponent.getComponentModel();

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
			component1.setAttribute("id", component1Model.getId());
			Element component2 = doc.createElement(Dom.COMPONENT);
			componentsElement.appendChild(component2);
			component2.setAttribute("id", component2Model.getId());
			
			// <name>
			Element name1 = doc.createElement(Dom.NAME);
			name1.setTextContent(component1Model.getName());
			component1.appendChild(name1);
			Element name2 = doc.createElement(Dom.NAME);
			name2.setTextContent(component2Model.getName());
			component2.appendChild(name2);
			
			// <model>
			Element model1 = doc.createElement(Dom.MODEL);
			model1.setTextContent(component1Model.getModel());
			component1.appendChild(model1);
			Element model2 = doc.createElement(Dom.MODEL);
			model2.setTextContent(component2Model.getModel());
			component2.appendChild(model2);
			
			// <simulated>
			Element simulated1 = doc.createElement(Dom.SIMULATED);
			simulated1.setTextContent(component1Model.getSimulated());
			component1.appendChild(simulated1);
			Element simulated2 = doc.createElement(Dom.SIMULATED);
			simulated2.setTextContent(component2Model.getSimulated());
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
			Map<Integer, String> transients1 = component1Model.getTransients();
			Map<Integer, String> transients2 = component2Model.getTransients();	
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
			Map<Integer, String> allGrids = component1Model.getGrids();
			allGrids.putAll(component2Model.getGrids());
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
			// TODO get data from GUI

			// write to xml file
			TransformerFactory transformerFactory = TransformerFactory
					.newInstance();
			Transformer transformer = transformerFactory.newTransformer();
			// TODO better way to do line breaks and indentation?
			transformer.setOutputProperty(OutputKeys.INDENT, "yes");
			transformer.setOutputProperty("{http://xml.apache.org/xslt}indent-amount", "3");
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
	
	public static void openCoupling(JPanel parent) {
		OpenFileChooser fileChooser = new OpenFileChooser(parent);
		File file = fileChooser.chooseFile();
		// open file
		// check against schema
		// extract components
		// extract coupling information
	}
	
}
