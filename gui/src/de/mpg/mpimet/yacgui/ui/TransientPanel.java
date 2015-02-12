/**
 * 
 */
package de.mpg.mpimet.yacgui.ui;

import java.awt.Color;
import java.awt.Dimension;
import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.Point;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.JCheckBox;
import javax.swing.JLabel;
import javax.swing.JPanel;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.utils.Align;

/**
 * Panel to show TransientsGridRef content
 * 
 */
public class TransientPanel extends JPanel implements ActionListener {

	private static final long serialVersionUID = 4825501860818004826L;

	private static final Color TRANSIENT_BACKGROUND = Color.white;
	private static final int TRANSIENT_GAP = 5;
	private static final String GRID_LABEL_PREFIX = "Grid: ";
	private static final String COLL_SIZE_PREFIX = "collect. size: ";

	private static final int ARROW_OFFSET = 10;

	private JCheckBox checkBox;

	private Align align;
	private int index;
	private GuiController guiController;

	public TransientPanel(Align align, int index, String transientStandardName, String gridName,
			Integer collectionSize) {

		// init members
		this.index = index;
		this.align = align;
		guiController = GuiController.getInstance();

		// init layout
		setLayout(new BoxLayout(this, BoxLayout.PAGE_AXIS));
		setBackground(TRANSIENT_BACKGROUND);

		JPanel basePanel = new JPanel();
		basePanel.setLayout(new GridBagLayout());
		GridBagConstraints c = new GridBagConstraints();
		basePanel.setBackground(TRANSIENT_BACKGROUND);
		
		// label: transient standard name
		JLabel label = new JLabel(transientStandardName);
		label.setBorder(BorderFactory.createEmptyBorder(TRANSIENT_GAP,
				TRANSIENT_GAP, TRANSIENT_GAP, TRANSIENT_GAP));
		
		// label: grid name
		JLabel gridLabel = new JLabel(GRID_LABEL_PREFIX + gridName);
		gridLabel.setBorder(BorderFactory.createEmptyBorder(0, TRANSIENT_GAP, 0, TRANSIENT_GAP));
		
		// checkbox
		checkBox = new JCheckBox();
		checkBox.setBackground(TRANSIENT_BACKGROUND);
		checkBox.setEnabled(false);
		
		//collection_size
		JLabel collSizeLabel = new JLabel(COLL_SIZE_PREFIX + collectionSize);
		collSizeLabel.setBorder(BorderFactory.createEmptyBorder(0, TRANSIENT_GAP, 0, TRANSIENT_GAP));
		
		// arrange: left side
		if (align.isLeft()) {
			
			// label
			c.fill = GridBagConstraints.HORIZONTAL;
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 0;
			c.gridy = 0;
			basePanel.add(label, c);
			
			// checkbox
			c.anchor = GridBagConstraints.LINE_END;
			c.weightx = 0;
			c.gridx = 1;
			c.gridy = 0;
			basePanel.add(checkBox, c);
			
			// grid
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 0;
			c.gridy = 1;
			basePanel.add(gridLabel, c);
			
			//collection_size
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 0;
			c.gridy = 2;
			basePanel.add(collSizeLabel, c);
		} 
		
		// arrange: right side
		else {
			
			// checkbox
			c.fill = GridBagConstraints.HORIZONTAL;
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 0;
			c.gridx = 0;
			c.gridy = 0;
			basePanel.add(checkBox, c);
			
			// label
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 1;
			c.gridy = 0;
			basePanel.add(label, c);
			
			// grid
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 1;
			c.gridy = 1;
			basePanel.add(gridLabel, c);
			
			//collection_size
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 1;
			c.gridy = 2;
			basePanel.add(collSizeLabel, c);
		}

		add(basePanel);

		basePanel.addMouseListener(new TransientPanelMouseListener(this));
		checkBox.addActionListener(this);
		checkBox.validate();
		validate();
	}
	
	public Align getAlign() {
		return align;
	}
	
	public int getIndex() {
		return index;
	}

	public void expand() {
		JPanel expandingPanel = new JPanel();
		expandingPanel.setLayout(new BoxLayout(expandingPanel, BoxLayout.LINE_AXIS));
		expandingPanel.setBackground(TRANSIENT_BACKGROUND);
		JCheckBox checkBox = new JCheckBox();
		checkBox.setBackground(TRANSIENT_BACKGROUND);
		if (align.isLeft()) {
			// fill space to the right
			expandingPanel.add(Box.createHorizontalGlue());
			// checkbox
			expandingPanel.add(checkBox);
		} else {
			// checkbox
			expandingPanel.add(checkBox);
			// gap
			expandingPanel.add(Box.createRigidArea(new Dimension(TRANSIENT_GAP, 0)));
			// fill space to the right
			expandingPanel.add(Box.createHorizontalGlue());
		}
		add(expandingPanel);
	}
	
	public void setChecked(boolean checked) {
		if (checked) {
			check();
		} else {
			uncheck();
		}
	}

	private void uncheck() {
		if (checkBox.isSelected()) {
			checkBox.setSelected(false);
		}
	}
	
	private void check() {
		if (!checkBox.isSelected()) {
			checkBox.setSelected(true);
		}
	}
	
	public boolean isChecked() {
		return checkBox.isSelected();
	}
	
	public void setCheckBoxEnabled(boolean enabled) {
		checkBox.setEnabled(enabled);
	}
	
	public boolean isCheckBoxEnabled() {
		return checkBox.isEnabled();
	}

	public Point getArrowPosition() {
		int x = checkBox.getX() + checkBox.getWidth() / 2;
		int y = checkBox.getY() + checkBox.getHeight() + ARROW_OFFSET;
		return new Point(x, y);
	}
	
	public Point getCheckBoxCenterPosition() {
		return new Point(checkBox.getX() + checkBox.getHeight() / 2 ,
				checkBox.getY() + checkBox.getWidth() / 2);
	}

	@Override
	public void actionPerformed(ActionEvent actionEvent) {

		// if the other side is not loaded do nothing
		if (!guiController.isStateFullyLoaded()) {
			return;
		}
		
		if (checkBox.isSelected()) {
			// checkbox has been checked
			guiController.checkCheckBox(align, index);
		} else {
			// checkbox has been unchecked
			guiController.uncheckCheckBox(align, index);
		}
	}
}
