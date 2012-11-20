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
import util.XmlDomHandler;
import xml.Component;

/**
 * javax.swing.JPanel for Component, holding transients with coupling 
 * information.<br>
 * 
 * Visualizes Component on GUI.<br>
 * 
 * Member Component componentModel holds information about represented 
 * component.
 */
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
	
	
	/**
	 * In a 2-component coupling, a component can be positioned on the left or 
	 * right side.
	 */
	public enum Align {
		LEFT, RIGHT;
		
		/**
		 * @return align of the other component
		 */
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
	
	/**
	 * Coupling direction: for a coupling, the transient can be either source or 
	 * target.
	 */
	public enum Direction {
		SOURCE, TARGET
	}
	
	/**
	 * javax.swing.JPanel for Transient.<br>
	 * 
	 * Visualizes transient of component with coupling information.
	 */
	public class TransientPanel extends JPanel implements ActionListener {
		
		private static final long serialVersionUID = 839446233619483048L;
		private String transientStandardName;
		private int index;
		private JCheckBox checkBox;
		private Point checkBoxPosition;
		private Direction direction;
		private TransientPanel connection;
		
		/**
		 * @param transientStandardName Transient Standard Name of transient
		 * @param index	position where to appear on the panel
		 */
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
		
		/**
		 * @return position of CheckBox relative to GlassPane
		 */
		public Point getCheckBoxPosition() {
			return checkBoxPosition;
		}
		
		/**
		 * Uncheck the CheckBox.
		 */
		public void uncheck() {
			if (checkBox.isSelected()) {
				checkBox.setSelected(false);
			}
		}
		
		/**
		 * @return true if transient is connected to another on the other 
		 * component
		 */
		public boolean isConnected() {
			return (connection != null);
		}
		
		/**
		 * Connects transient to given transient on other component.
		 * 
		 * @param other reference to TransientPanel on other component
		 */
		public void setConnected(TransientPanel other) {
			connection = other;
		}
		
		/**
		 * Disconnect transient from coupled transient on other component.
		 */
		public void setDisconnected() {
			connection = null;
			checkBox.setSelected(false);
		}
		
		/**
		 * Specifies behavior of checking/unchecking CheckBox.
		 */
		/* (non-Javadoc)
		 * @see java.awt.event.ActionListener#actionPerformed(java.awt.event.ActionEvent)
		 */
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
		
		/**
		 * Calculates the position of CheckBox relative to GlassPane and saves 
		 * it in member checkBoxPosition.
		 */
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
		
		/**
		 * Calculates position of CheckBox on GlassPane.
		 * 
		 * @return position of CheckBox on GlassPane
		 */
		private Point getPointOnGlassPane() {
			int x = checkBox.getX();
			int y = checkBox.getY();
			return SwingUtilities.convertPoint(this, x, y,
					parent.getGlassPane());
		}
		
		/**
		 * Uncheck CheckBoxes of all other transients if it is not connected to 
		 * a transient on the other component.
		 */
		private void uncheckOthers() {
			for (String name : transientStandardNames) {
				if (name.equals(transientStandardName)) continue;
				TransientPanel panel = transientPanels.get(name);
				if (!panel.isConnected()) {
					panel.uncheck();
				}
			}
		}
		
		/**
		 * Connect this transient to the last selected transient of the other 
		 * component.
		 */
		private void connect() {
			connection = parent.getLastSelectedConnection(align.getOther());
			connection.setConnected(this);
		}
		
		/**
		 * Disconnect this transient from transient on other component.
		 */
		private void disconnect() {
			uncheckOthers();
			connection.uncheckOthers();
			connection.setDisconnected();
			connection = null;
			parent.removeLines(checkBoxPosition.x, checkBoxPosition.y);			
		}
		
	} // public class TransientPanel extends JPanel implements ActionListener {
	
	/**
	 * @param parent CouplingGui where ComponentPanel will be placed on
	 * @param defaultTitle will be printed as title
	 * @param align positioned at left or right side
	 */
	public ComponentPanel(CouplingGui parent, String defaultTitle, Align align) {
		setLayout(new BorderLayout());
		initHeader(defaultTitle);
		initBody();
		this.parent = parent;
		this.align = align;
		transientPanels = new HashMap<String, TransientPanel>();
		transientStandardNames = new ArrayList<String>();
	}
	
	/**
	 * Load component from XML and repaint panel.
	 * 
	 * @param xmlFile component xml file
	 */
	public void loadXML(File xmlFile) {
		String xml = xmlFile.getPath();
		XmlDomHandler handler = new XmlDomHandler(xml);
		componentModel = handler.buildComponent();
		repaint();
	}
	
	/**
	 * Return TransientPanel at given index.
	 * 
	 * @param index of transient
	 * @return TransientPanel at index
	 */
	public TransientPanel getTransientPanel(int index) {
		String transientStandardName = transientStandardNames.get(index);
		return transientPanels.get(transientStandardName);
	}
	
	/**
	 * @return data model of this component
	 */
	public Component getComponentModel() {
		return componentModel;
	}

	/**
	 * Paint component panel with all transients.
	 */
	/* (non-Javadoc)
	 * @see javax.swing.JComponent#paintComponent(java.awt.Graphics)
	 */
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
	
	/**
	 * Initialize empty header panel with title button and its onClick 
	 * functionality.
	 * 
	 * @param defaultTitle will set the default title of title button
	 */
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
	
	/**
	 * Initialize empty body panel.
	 */
	private void initBody() {
		bodyPanel = new JPanel();
		bodyPanel.setLayout(new BoxLayout(bodyPanel, BoxLayout.PAGE_AXIS));
		bodyPanel.setBorder(BorderFactory.createTitledBorder("Transients"));
		add(bodyPanel, BorderLayout.CENTER);
	}
}
