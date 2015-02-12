/**
 * 
 */
package de.mpg.mpimet.yacgui.ui;

import java.awt.BorderLayout;
import java.awt.Color;
import java.awt.Dimension;
import java.awt.Graphics;
import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.Point;
import java.awt.Rectangle;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.HashMap;
import java.util.List;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.JButton;
import javax.swing.JPanel;
import javax.swing.JScrollPane;
import javax.swing.JViewport;
import javax.swing.SwingUtilities;
import javax.swing.event.ChangeEvent;
import javax.swing.event.ChangeListener;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.utils.Align;
import de.mpg.mpimet.yacgui.utils.ConsoleErrorHandler;
import de.mpg.mpimet.yacgui.xml.TransientGridRef;

/**
 * Panel that contains component data and the button above to open new component 
 * 
 * @author Maxim Yastremsky
 */
public class ComponentPanel extends JPanel implements ChangeListener {

	private static final long serialVersionUID = 616085318672002223L;

	private static final String DEFAULT_TITLE_LEFT = "Component 1";
	private static final String DEFAULT_TITLE_RIGHT = "Component 2";
	private static final String BUTTON_TOOLTIP = "Click to load component";
	private static final String BODY_TITLE = "Transients";
	private static final int BODY_GAP = 10;

	private JPanel headerPanel;
	private JPanel bodyPanel;
	private JButton titleButton;
	private HashMap<Integer, TransientPanel> transientPanels;

	private Align align;
	private GuiController guiController;

	private JViewport viewPort;

	public ComponentPanel(Align align) {
		this.align = align;
		setLayout(new BorderLayout());
		guiController = GuiController.getInstance();
		transientPanels = new HashMap<Integer, TransientPanel>();
		initHeader();
		initBody();
	}

	public void setButtonTitle(String title) {
		titleButton.setText(title);
	}
	
	public boolean isEmpty() {
		boolean hasDefaultTitle = false;
		if (align.isLeft()) {
			hasDefaultTitle = titleButton.getText().equals(DEFAULT_TITLE_LEFT);
		} else {
			hasDefaultTitle = titleButton.getText().equals(DEFAULT_TITLE_RIGHT);
		}
		return (hasDefaultTitle && transientPanels.isEmpty());
	}

	/**
	 * 
	 * TODO: refactoring: better to pass transient_grid_refs objects 
	 * 
	 * @param transientStandardNames
	 * @param gridNames
	 */
	public void loadTransientPanels(List<String> transientStandardNames, List<String> gridNames,
			List<Integer> collectionSizes) {
		transientPanels.clear();
		if (transientStandardNames.size() != gridNames.size() || gridNames.size() != collectionSizes.size()) {
			ConsoleErrorHandler.error("Lists transientStandardNames, gridNames and collectionSizes are expected to be of equal size.");
			return;
		}
		for (int i = 0; i < transientStandardNames.size(); i++) {
			TransientPanel panel = new TransientPanel(align, i, transientStandardNames.get(i), 
					gridNames.get(i), collectionSizes.get(i));
			transientPanels.put(i, panel);
		}
	}
	
	//TODO finish refactoring
	public void loadTransientGridRefs(List<TransientGridRef> refs) {
		for (int i = 0; i< refs.size(); i++) {
			TransientGridRef ref = refs.get(i);
//			transientPanels.put(i, new TransientPanel(align, i, transientStandardName, gridName, collectionSize));
		}
	}
	
	public void setAllCheckBoxesEnabled(boolean enabled) {
		for (TransientPanel panel : transientPanels.values()) {
			panel.setCheckBoxEnabled(enabled);
		}
	}
	
	public boolean allCheckBoxesAreEnabled() {
		for (TransientPanel panel : transientPanels.values()) {
			if (!panel.isCheckBoxEnabled()) {
				return false;
			}
		}
		return true;
	}
	
	public boolean allCheckBoxesAreDisabled() {
		for (TransientPanel panel : transientPanels.values()) {
			if (panel.isCheckBoxEnabled()) {
				return false;
			}
		}
		return true;
	}
	
	public void setCheckBoxEnabled(int index, boolean enabled) {
		transientPanels.get(index).setCheckBoxEnabled(enabled);
	}
	
	public void uncheckAllCheckBoxes() {
		for (TransientPanel panel : transientPanels.values()) {
			panel.setChecked(false);
		}
	}
	
	public void setCheckBoxChecked(int index, boolean checked) {
		transientPanels.get(index).setChecked(checked);
	}
	
	public Point getRelativeCheckBoxArrowPosition(int index, ConnectionsGlassPane glassPane) {
		Point arrowPos = transientPanels.get(index).getArrowPosition();
		return SwingUtilities.convertPoint(transientPanels.get(index), arrowPos, glassPane);
	}
	
	public void expandTransientPanel(int index) {
		transientPanels.get(index).expand();
	}

	@Override
	public void paintComponent(Graphics graphics) {
		super.paintComponent(graphics);
		this.setBackground(Color.white);
		graphics.setColor(Color.black);

		bodyPanel.removeAll();

		if (!transientPanels.isEmpty()) {
			GridBagConstraints c = new GridBagConstraints();
			for (int i = 0; i < transientPanels.size(); i++) {
				
				// add TransientPanel to body
				c.fill = GridBagConstraints.HORIZONTAL;
				c.gridx = 0;
				c.gridy = i*2;
				c.weightx = 1;
				bodyPanel.add(transientPanels.get(i), c);
				
				// leave some space
				c.gridx = 0;
				c.gridy = i * 2 + 1;
				bodyPanel.add(Box.createRigidArea(new Dimension(0, BODY_GAP)),
						c);
			}
			
			// fill space on bottom to make transients start on top
			c.weighty = 1;
			bodyPanel.add(Box.createRigidArea(new Dimension(0, BODY_GAP)), c);
		}

		validate();
	}

	private void initHeader() {
		headerPanel = new JPanel();
		if (align.isLeft()) {
			titleButton = new JButton(DEFAULT_TITLE_LEFT);
		} else {
			titleButton = new JButton(DEFAULT_TITLE_RIGHT);
		}
		titleButton.setToolTipText(BUTTON_TOOLTIP);
		titleButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				guiController.openComponent(align, null);
			}
		});
		headerPanel.add(titleButton);
		add(headerPanel, BorderLayout.NORTH);
	}

	private void initBody() {
		bodyPanel = new JPanel();
		bodyPanel.setLayout(new GridBagLayout());

		JScrollPane listScroller = new JScrollPane(bodyPanel);
		listScroller.setBorder(BorderFactory.createTitledBorder(BODY_TITLE));
		viewPort = listScroller.getViewport();
		viewPort.addChangeListener(this);
		
		add(listScroller, BorderLayout.CENTER);
	}

	@Override
	public void stateChanged(ChangeEvent e) {
		guiController.repaintGlassPane();
	}
	
	public boolean isCheckBoxVisible(int index) {
		if (transientPanels.isEmpty()) {
			return false;
		}
		
		TransientPanel chosenTransientPanel = transientPanels.get(index); 
		Point checkBoxCenterPos = chosenTransientPanel.getCheckBoxCenterPosition();
		
		//get point of checkBox's center position in the main ComponentPanel
		Point checkBoxPosInPanel = SwingUtilities.convertPoint(chosenTransientPanel, checkBoxCenterPos, bodyPanel);
		
		Rectangle visibleRect = viewPort.getVisibleRect();
		visibleRect.setLocation(viewPort.getViewPosition());
		
		return visibleRect.contains(checkBoxPosInPanel);
	}
}
