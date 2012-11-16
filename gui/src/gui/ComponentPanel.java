/**
 * @file ComponentPanel.java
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

package gui;

import java.awt.BorderLayout;
import java.awt.Color;
import java.awt.Dimension;
import java.awt.Graphics;
import java.awt.Point;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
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
import javax.swing.SwingUtilities;

import util.OpenFileChooser;
import xml.Component;
import xml.XmlDomHandler;

public class ComponentPanel extends JPanel {

	private static final long serialVersionUID = 6236075465182952575L;
	private static final Color TRANSIENT_BACKGROUND = Color.white;
	private static final Dimension TRANSIENT_MAX_SIZE = new Dimension(250, 25);
	private static final int TRANSIENT_GAP = 5;
	private static final int BODY_GAP = 10;
	
	private CouplingGui parent;
	private Component componentModel;
	private JPanel headerPanel;
	private JPanel bodyPanel;
	private JButton titleButton;
	private HashMap<String, TransientPanel> transientPanels;
	private ArrayList<String> transientStandardNames;
	private final Align align;
	
	
	public enum Align {
		LEFT, RIGHT;
		
		public Align getOther() {
			switch (this) {
			case LEFT:
				return RIGHT;
			case RIGHT:
				return LEFT;
			default:
				return null;
			}
		}
	}
	
	public enum Direction {
		SOURCE, TARGET
	}
	
	public class TransientPanel extends JPanel implements ActionListener {
		
		private static final long serialVersionUID = 839446233619483048L;
		private String transientStandardName;
		private int index;
		private JCheckBox checkBox;
		private Point checkBoxPosition;
		private Direction direction;
		private TransientPanel connection;
		
		public TransientPanel(String transientStandardName, int index) {
			this.transientStandardName = transientStandardName;
			this.index = index;
			checkBox = new JCheckBox();			
			setLayout(new BoxLayout(this, BoxLayout.LINE_AXIS));
			setBackground(TRANSIENT_BACKGROUND);
			setMaximumSize(TRANSIENT_MAX_SIZE);
			JLabel label = new JLabel(transientStandardName,
					SwingConstants.LEFT);
			label.setBorder(BorderFactory.createEmptyBorder(TRANSIENT_GAP, 
					TRANSIENT_GAP, TRANSIENT_GAP, TRANSIENT_GAP));
			
			switch (align) {
			case LEFT:
				add(label);
				add(Box.createHorizontalGlue());
				checkBox.setBackground(TRANSIENT_BACKGROUND);
				add(checkBox);
				break;
			case RIGHT:
				checkBox.setBackground(TRANSIENT_BACKGROUND);
				add(checkBox);
				add(Box.createRigidArea(new Dimension(TRANSIENT_GAP, 0)));
				add(label);
				break;
			default:
				add(label);
				break;
			}
			
			checkBox.addActionListener(this);
		}
		
		public Point getCheckBoxPosition() {
			return checkBoxPosition;
		}
		
		public void uncheck() {
			if (checkBox.isSelected()) {
				checkBox.setSelected(false);
			}
		}
		
		public boolean isConnected() {
			return (connection != null);
		}
		
		public void setConnected(TransientPanel other) {
			connection = other;
		}
		
		public void setDisconnected() {
			connection = null;
			checkBox.setSelected(false);
		}
		
		@Override
		public void actionPerformed(ActionEvent arg0) {
			
			if (!checkBox.isSelected()) {
				parent.resetSelectedTransients();
				if (isConnected()) {
					disconnect();
				}
				return;
			}
			
			if (checkBoxPosition == null) {
				setCheckBoxPosition();
			}
			
			uncheckOthers();
			parent.setLastSelectedTransient(index, align);
			if (parent.hasSelectedTransient(align.getOther())) {
				
				// register connection
				connect();
				
				// draw line
				if (checkBoxPosition == null) {
					checkBoxPosition = getPointOnGlassPane();
				}
				Point otherPosition = connection.getCheckBoxPosition();
				parent.drawLine(otherPosition.x, otherPosition.y, 
						checkBoxPosition.x, checkBoxPosition.y);
				
				// set last selected to 0
				parent.resetSelectedTransients();				
			}			
		}
		
		private void setCheckBoxPosition() {
			int x = checkBox.getX();
			int y = checkBox.getY();
			y += checkBox.getHeight() / 2;
			if (align == Align.LEFT) {
				x += checkBox.getWidth();	
			}
			checkBoxPosition = SwingUtilities.convertPoint(this, x, y,
					parent.getGlassPane());
		}
		
		private Point getPointOnGlassPane() {
			int x = checkBox.getX();
			int y = checkBox.getY();
			return SwingUtilities.convertPoint(this, x, y,
					parent.getGlassPane());
		}
		
		private void uncheckOthers() {
			for (String name : transientStandardNames) {
				if (name.equals(transientStandardName)) continue;
				TransientPanel panel = transientPanels.get(name);
				if (!panel.isConnected()) {
					panel.uncheck();
				}
			}
		}
		
		private void connect() {
			connection = parent.getLastSelectedConnection(align.getOther());
			connection.setConnected(this);
		}
		
		private void disconnect() {
			uncheckOthers();
			connection.uncheckOthers();
			connection.setDisconnected();
			connection = null;
			parent.removeLines(checkBoxPosition.x, checkBoxPosition.y);			
		}
	}
	
	public ComponentPanel(CouplingGui parent, String defaultTitle, Align align) {
		setLayout(new BorderLayout());
		initHeader(defaultTitle);
		initBody();
		this.parent = parent;
		this.align = align;
		transientPanels = new HashMap<String, TransientPanel>();
		transientStandardNames = new ArrayList<String>();
	}
	
	public void loadXML(File xmlFile) {
		String xml = xmlFile.getPath();
		XmlDomHandler handler = new XmlDomHandler(xml);
		componentModel = handler.buildComponent();
		repaint();
	}
	
	public TransientPanel getTransientPanel(int index) {
		String transientStandardName = transientStandardNames.get(index);
		return transientPanels.get(transientStandardName);
	}
	
	public Component getComponentModel() {
		return componentModel;
	}

	@Override
	public void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
		this.setBackground(Color.white);
		graphics.setColor(Color.black);
		
		bodyPanel.removeAll();
		
		if (componentModel != null) {
			
			titleButton.setText(componentModel.getName());
			
			// <id>
//			graphics.drawString("ID: " + modelComponent.getId(), 25, 50);

			// <model>
//			graphics.drawString("Model: " + modelComponent.getModel(), 25, 75);

			// <simulated>
//			graphics.drawString("Simulated: " + modelComponent.getSimulated(), 25, 100);

			// <transients>
			bodyPanel.add(Box.createRigidArea(new Dimension(0, BODY_GAP)));
			Map<Integer, String> transients = componentModel.getTransients();
			List<Integer> transientIds = new ArrayList<Integer>(transients.keySet());
			Collections.sort(transientIds);
			int i = 0;
			for (Integer id : transientIds) {
				TransientPanel transientPanel;
				String transientStandardName = transients.get(id);
				
				// objects already present? -> just repaint? 
				if (transientPanels.containsKey(transientStandardName)) {
					// reuse old ones
					transientPanel = transientPanels.get(transientStandardName);
				} else {	
					// create new objects
					transientPanel = new TransientPanel(transientStandardName, i);	
					transientPanels.put(transientStandardName, transientPanel);
					transientStandardNames.add(transientStandardName);
				}
				bodyPanel.add(transientPanel);
				bodyPanel.add(Box.createRigidArea(new Dimension(0, BODY_GAP)));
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
			
			validate();	// makes components appear e.g. after resize
			
		}
	}
	
	private void initHeader(String defaultTitle) {
		headerPanel = new JPanel();
		titleButton = new JButton(defaultTitle);
		// TODO make it look nice
//		titleButton.setBorderPainted(false);
//		titleButton.setBackground(Color.white);
		final JPanel parent = this;
		titleButton.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent e) {
				OpenFileChooser fileChooser = new OpenFileChooser(parent);
				File file = fileChooser.chooseFile();
				loadXML(file);
			}
		});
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
