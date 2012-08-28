package gui;

import java.awt.Color;
import java.awt.Graphics;
import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;

import javax.swing.JButton;
import javax.swing.JPanel;

import xml.Component;
import xml.XmlDomHandler;

public class ComponentPanel extends JPanel {

	private static final long serialVersionUID = 6236075465182952575L;
	
	private Component component;
	private JButton titleButton;
	
	public ComponentPanel(String defaultTitle) {
		setUpTitleButton(defaultTitle);
	}
	
	public void openXML(File xmlFile) {
		String xml = xmlFile.getPath();
		XmlDomHandler handler = new XmlDomHandler(xml);
		component = handler.buildComponent();
		repaint();
	}

	@Override
	public void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
		this.setBackground(Color.white);
		graphics.setColor(Color.black);
		
		if (component != null) {
			
			titleButton.setText(component.getName());
			
			// <id>
			graphics.drawString("ID: " + component.getId(), 25, 50);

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
	
	private void setUpTitleButton(String defaultTitle) {
		titleButton = new JButton(defaultTitle);
		// TODO make it look nice
//		titleButton.setBorderPainted(false);
//		titleButton.setBackground(Color.white);
		titleButton.addActionListener(new OpenFileChooser(ComponentPanel.this));
		add(titleButton);
	}
}
