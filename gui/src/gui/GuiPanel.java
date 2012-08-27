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
	
	private Component component;
	
	public void setComponent(Component component) {
		this.component = component;
	}
	
	// TODO starting point px
	// TODO component2 -> 2 panels on 1 GUI?
	// TODO new file -> delete content of previous one

	@Override
	public void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
		this.setBackground(Color.white);
		graphics.setColor(Color.black);
		
		if (component != null) {

			// <id>
			graphics.drawString("ID: " + component.getId(), 25, 25);

			// <name>
			graphics.drawString("Name: " + component.getName(), 25, 50);

			// <model>
			graphics.drawString("Model: " + component.getModel(), 25, 75);

			// <simulated>
			graphics.drawString("Simulated: " + component.getSimulated(), 25, 100);

			// <transients>
			Map<Integer, String> transients = component.getTransients();
			List<Integer> transientIds = new ArrayList<Integer>(transients.keySet());
			Collections.sort(transientIds);
			int i = 0;
			for (Integer id : transientIds) {
				graphics.drawString("Tansient " + id
						+ ": Standard Name: " + transients.get(id), 25,
						125 + i * 25);
				++i;
			}

			// <grids>
			Map<Integer, String> grids = component.getGrids();
			List<Integer> gridIds = new ArrayList<Integer>(grids.keySet());
			Collections.sort(gridIds);
			for (Integer id : gridIds) {
				graphics.drawString("Grid " + id + ": Name: "
						+ grids.get(id), 25, 125 + i * 25);
				++i;
			}
			
		}
	}
}
