package gui;
import java.awt.Color;
import java.awt.Graphics;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;

import javax.swing.JPanel;

import org.w3c.dom.Element;
import org.w3c.dom.NodeList;

import xml.Component;
import xml.Dom;
import xml.XmlDomHandler;

public class GuiPanel extends JPanel {

	private static final long serialVersionUID = 6236075465182952575L;
	
	private Component component1;
	private Component component2;
	
	public void setComponent1(Component component) {
		component1 = component;
	}
	
	// TODO component2

	@Override
	public void paint(Graphics graphics) {
		super.paintComponents(graphics);
		this.setBackground(Color.white);
		
		graphics.setColor(Color.black);
		
		if (component1 != null) {

			// <id>
			graphics.drawString("ID: " + component1.getId(), 25, 25);

			// <name>
			graphics.drawString("Name: " + component1.getName(), 25, 50);

			// <model>
			graphics.drawString("Model: " + component1.getModel(), 25, 75);

			// <simulated>
			graphics.drawString("Simulated: " + component1.getSimulated(), 25, 100);

			// <transients>
			Map<Integer, String> transients = component1.getTransients();
			List<Integer> transientIds = new ArrayList<Integer>(transients.keySet());
			Collections.sort(transientIds);
			int i = 0;
			for (Integer id : transientIds) {
//				Element transientElement = (Element) transients.item(i);
//				String idAttribute = transientElement.getAttribute(Dom.ID);
//				String standardNameAttribute = transientElement
//						.getAttribute(Dom.TRANSIENT_STANDARD_NAME);
				graphics.drawString("Tansient " + id
						+ ": Standard Name: " + transients.get(id), 25,
						125 + i * 25);
				++i;
			}

			// <grids>
//			NodeList grids = root.getElementsByTagName(Dom.GRID);
			Map<Integer, String> grids = component1.getGrids();
			List<Integer> gridIds = new ArrayList<Integer>(grids.keySet());
			Collections.sort(gridIds);
			i = 0;
			for (Integer id : gridIds) {
//				Element gridElement = (Element) grids.item(i);
//				String idAttribute = gridElement.getAttribute(Dom.ID);
//				String nameValue = gridElement.getTextContent();
				graphics.drawString("Grid " + id + ": Name: "
						+ grids.get(id), 25, 125 + grids.size() * 25 + i
						* 25);
				++i;
			}

		}
		
		// TODO
	}
}
