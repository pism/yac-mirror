package gui;

import java.awt.BorderLayout;
import java.awt.Color;
import java.awt.Dimension;
import java.awt.FlowLayout;
import java.awt.Graphics;
import java.awt.GridLayout;
import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.SwingConstants;
import javax.swing.border.Border;

import xml.Component;
import xml.XmlDomHandler;

public class ComponentPanel extends JPanel {

	private static final long serialVersionUID = 6236075465182952575L;
	
	private Component modelComponent;
	private JPanel headerPanel;
	private JPanel bodyPanel;
	private JButton titleButton;
	private Align align;
	
	public enum Align {
		LEFT, RIGHT
	}
	
	public ComponentPanel(String defaultTitle, Align align) {
		setLayout(new BorderLayout());
		initHeader(defaultTitle);
		initBody();
		this.align = align;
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
			for (Integer id : transientIds) {
				JPanel transientPanel = new JPanel();		
				transientPanel.setLayout(new BoxLayout(transientPanel, BoxLayout.LINE_AXIS));
				transientPanel.setBackground(Color.green);
				transientPanel.setMaximumSize(new Dimension(250, 25));				

				JLabel text = new JLabel(transients.get(id),
						SwingConstants.LEFT);
				text.setBorder(BorderFactory.createEmptyBorder(5, 5, 5, 5));				
				switch (align) {
				case LEFT:
					transientPanel.add(text);
					transientPanel.add(Box.createHorizontalGlue());
					JCheckBox checkBox = new JCheckBox();
					checkBox.setBackground(Color.green);
					transientPanel.add(checkBox);
					break;
				case RIGHT:
					checkBox = new JCheckBox();
					checkBox.setBackground(Color.green);
					transientPanel.add(checkBox);
					transientPanel.add(Box.createRigidArea(new Dimension(5, 0)));
					transientPanel.add(text);
					break;
				default:
					transientPanel.add(text);
					break;
				}
				
				bodyPanel.add(transientPanel);
				bodyPanel.add(Box.createRigidArea(new Dimension(0, 10)));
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
			
			validate();	// makes components appear e.g. after resize
			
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
