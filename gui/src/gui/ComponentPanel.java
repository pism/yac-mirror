package gui;

import java.awt.BorderLayout;
import java.awt.Color;
import java.awt.Dimension;
import java.awt.FlowLayout;
import java.awt.Graphics;
import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.Border;

import xml.Component;
import xml.XmlDomHandler;

public class ComponentPanel extends JPanel {

	private static final long serialVersionUID = 6236075465182952575L;
	
	private Component modelComponent;
	private JPanel headerPanel;
	private JPanel bodyPanel;
	private JButton titleButton;
	
	public ComponentPanel(String defaultTitle) {
		setLayout(new BorderLayout());
		initHeader(defaultTitle);
		initBody();
	}
	
	public void openXML(File xmlFile) {
		String xml = xmlFile.getPath();
		XmlDomHandler handler = new XmlDomHandler(xml);
		modelComponent = handler.buildComponent();
		repaint();
	}

	@Override
	public void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
		this.setBackground(Color.white);
		graphics.setColor(Color.black);
		
		bodyPanel.removeAll();
		
		if (modelComponent != null) {
			
			titleButton.setText(modelComponent.getName());
			
			// <id>
			graphics.drawString("ID: " + modelComponent.getId(), 25, 50);

			// <model>
			graphics.drawString("Model: " + modelComponent.getModel(), 25, 75);

			// <simulated>
			graphics.drawString("Simulated: " + modelComponent.getSimulated(), 25, 100);

			// <transients>
			bodyPanel.add(Box.createRigidArea(new Dimension(0, 10)));
			Map<Integer, String> transients = modelComponent.getTransients();
			List<Integer> transientIds = new ArrayList<Integer>(transients.keySet());
			Collections.sort(transientIds);
			int i = 0;
			for (Integer id : transientIds) {
				JPanel transientPanel = new JPanel();
				transientPanel.setBackground(Color.green);
				transientPanel.setMaximumSize(new Dimension(250, 25));
				JLabel text = new JLabel(transients.get(id));
				transientPanel.add(text);
				bodyPanel.add(transientPanel);
				bodyPanel.add(Box.createRigidArea(new Dimension(0, 10)));
////				graphics.drawString("Tansient " + id
////						+ ": Standard Name: " + transients.get(id), 25,
////						125 + i * 25);
				++i;
			}
//
//			// <grids>
//			Map<Integer, String> grids = component.getGrids();
//			List<Integer> gridIds = new ArrayList<Integer>(grids.keySet());
//			Collections.sort(gridIds);
//			for (Integer id : gridIds) {
//				graphics.drawString("Grid " + id + ": Name: "
//						+ grids.get(id), 25, 125 + i * 25);
//				++i;
//			}
			
		}
	}
	
	private void initHeader(String defaultTitle) {
		headerPanel = new JPanel();
		titleButton = new JButton(defaultTitle);
		// TODO make it look nice
//		titleButton.setBorderPainted(false);
//		titleButton.setBackground(Color.white);
		titleButton.addActionListener(new OpenFileChooser(ComponentPanel.this));
		headerPanel.add(titleButton);
		add(headerPanel, BorderLayout.NORTH);
	}
	
	private void initBody() {
		bodyPanel = new JPanel();
		bodyPanel.setLayout(new BoxLayout(bodyPanel, BoxLayout.PAGE_AXIS));
		bodyPanel.setBorder(BorderFactory.createTitledBorder("Transients"));
		add(bodyPanel, BorderLayout.CENTER);
	}
}
