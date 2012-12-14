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
import javax.swing.JPanel;

import util.Align;
import util.OpenFileChooser;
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
	private static final int BODY_GAP = 10;
	
	private GuiController guiController;
	private JPanel headerPanel;
	private JPanel bodyPanel;
	private JButton titleButton;
	private HashMap<String, TransientPanel> transientPanels;
	private ArrayList<String> transientStandardNames;
	private final Align align;
	
	/**
	 * @param parent CouplingGui where ComponentPanel will be placed on
	 * @param defaultTitle will be printed as title
	 * @param align positioned at left or right side
	 */
	public ComponentPanel(String defaultTitle, Align align) {
		guiController = GuiController.getInstance();
		transientPanels = new HashMap<String, TransientPanel>();
		transientStandardNames = new ArrayList<String>();
		this.align = align;
		setLayout(new BorderLayout());
		initHeader(defaultTitle);
		initBody();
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
		
		Component componentModel = guiController.getComponentModel(align);
		if (componentModel != null) {
			
			titleButton.setText(componentModel.getName());

			// <transients>
			bodyPanel.add(Box.createRigidArea(new Dimension(0, BODY_GAP)));
//			List<Integer> transientIds = guiController.getTransientIds(align);
			List<String> transientStandardNames = guiController.getTransientStandardNames(align);
//			Map<Integer, String> transients = componentModel.getTransients()();
//			List<Integer> transientIds = new ArrayList<Integer>(
//					transients.keySet());
//			Collections.sort(transientIds);
			int i = 0;
			for (String transientStandardName : transientStandardNames) {
				TransientPanel transientPanel;
//				String transientStandardName = transientStandardNames.get(i);
				
				// objects already present? -> just repaint? 
				if (transientPanels.containsKey(transientStandardName)) {
					// reuse old ones
					transientPanel = transientPanels.get(transientStandardName);
				} else {	
					// create new objects
					transientPanel = new TransientPanel(transientStandardName,
							i, align);
					transientPanels.put(transientStandardName, transientPanel);
					this.transientStandardNames.add(transientStandardName);
				}
				bodyPanel.add(transientPanel);
				bodyPanel.add(Box.createRigidArea(new Dimension(0, BODY_GAP)));
				++i;
			}
			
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
		final ComponentPanel parent = this;
		titleButton.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent e) {
				OpenFileChooser fileChooser = new OpenFileChooser(parent);
				File file = fileChooser.chooseFile();
				guiController.loadComponentIntoComponentPanel(file, parent,
						align);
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
