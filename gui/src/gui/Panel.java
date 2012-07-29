package gui;
import java.awt.Color;
import java.awt.Graphics;

import javax.swing.JPanel;
import javax.swing.text.StyledEditorKit.ItalicAction;

import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.NodeList;

import xml.Dom;
import xml.XmlDomHandler;

public class Panel extends JPanel {

	private static final long serialVersionUID = 6236075465182952575L;
	
	private XmlDomHandler handler;
	
	public Panel(XmlDomHandler handler) {
		this.handler = handler;
	}

	@Override
	public void paint(Graphics graphics) {
		super.paintComponents(graphics);
		this.setBackground(Color.white);
		
		graphics.setColor(Color.black);		
		Element root = handler.getRootElement();
		
		// <id>
		NodeList id = root.getElementsByTagName(Dom.ID);
		String idVal = id.item(0).getTextContent();
		graphics.drawString("ID: " + idVal, 25, 25);
		
		// <name>
		NodeList name = root.getElementsByTagName(Dom.NAME);
		String nameVal = name.item(0).getTextContent();
		graphics.drawString("Name: " + nameVal, 25, 50);
		
		// <model>
		NodeList model = root.getElementsByTagName(Dom.MODEL);
		String modelVal = model.item(0).getTextContent();
		graphics.drawString("Model: " + modelVal, 25, 75);
		
		// <simulated>
		NodeList simulated = root.getElementsByTagName(Dom.SIMULATED);
		String simulatedVal = simulated.item(0).getTextContent();
		graphics.drawString("Simulated: " + simulatedVal, 25, 100);
		
		// <transients>
		NodeList transients = root.getElementsByTagName(Dom.TRANSIENT);
		for (int i = 0; i < transients.getLength(); i++) {
			Element transientElement = (Element) transients.item(i);
			String idAttribute = transientElement.getAttribute(Dom.ID);
			String standardNameAttribute = transientElement
					.getAttribute(Dom.TRANSIENT_STANDARD_NAME);
			graphics.drawString("Tansient " + idAttribute + ": Standard Name: " 
					+ standardNameAttribute, 25, 125 + i*25);
		}
		
		// <grids>
		NodeList grids = root.getElementsByTagName(Dom.GRID);
		for (int i = 0; i < grids.getLength(); i++) {
			Element gridElement = (Element) grids.item(i);
			String idAttribute = gridElement.getAttribute(Dom.ID);
			String nameValue = gridElement.getTextContent();
			graphics.drawString("Grid " + idAttribute + ": Name: " + nameValue, 
					25, 125 + transients.getLength()*25 + i*25);
		}
		
		// TODO
	}
}
