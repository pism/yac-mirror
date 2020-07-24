/**
 * 
 */
package de.mpg.mpimet.yacgui.ui;

import java.awt.Color;
import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.Point;
import java.awt.Toolkit;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.MouseEvent;
import java.awt.event.MouseListener;

import javax.swing.BorderFactory;
import javax.swing.JCheckBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.Timer;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.model.Model.Align;

/**
 * Copyright (c) 2013 Max-Planck-Institute for Meteorology, Hamburg.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 *   - Neither the name of Oracle or the names of its
 *     contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * Panel to show TransientsGridRef content
 */

public class TransientPanel extends JPanel implements ActionListener, MouseListener {
	
	public interface onMouseCursorViewEnterEventListener {
		void onMouseCursorViewExit(TransientPanel panel);
	}

	private static final long serialVersionUID = 4825501860818004826L;

	public static final Color BG_DEFAULT = Color.WHITE;
	public static final Color BG_UNDER_MOUSE = new Color(225, 225, 225);
	
	public static final Color BG_SELECTED_STATE = new Color(210, 210, 210);
	public static final Color BG_SELECTED_UNDER_MOUSE = Color.LIGHT_GRAY;

	private static final int TRANSIENT_GAP = 5;
	private static final String GRID_LABEL_PREFIX = "Grid: ";
	private static final String COLL_SIZE_PREFIX = "collect. size: ";
	
	public static class TransientPanelData {
		String transientStandardName;
		String gridName;
		int collectionSize;
		
		public TransientPanelData(String stardName, String gridName, int colSize) {
			this.transientStandardName = stardName;
			this.gridName = gridName;
			this.collectionSize = colSize;
		}
	}

	private static final int ARROW_OFFSET = 10;

	private GuiController guiController;

	private JCheckBox checkBox;

	private Align align;
	private int index;

	private TransientPanel pairedPanel;
	
	private boolean isSelectedState;

	private Color bgColor = BG_DEFAULT;
	private Color highlightedBgColor = BG_UNDER_MOUSE;

	private boolean wasDoubleClick = false;

	private onMouseCursorViewEnterEventListener listener;

	private boolean isBgHighlighted;
	
	
	public TransientPanel(onMouseCursorViewEnterEventListener listener, Align align, 
			int index, TransientPanelData data) {
		
		this.listener = listener;

		// init members
		this.index = index;
		this.align = align;
		guiController = GuiController.getInstance();

		// init layout
		setLayout(new GridBagLayout());
		setBackground(BG_DEFAULT);

		GridBagConstraints c = new GridBagConstraints();
		
		// label: transient standard name
		JLabel label = new JLabel(data.transientStandardName);
		label.setBorder(BorderFactory.createEmptyBorder(TRANSIENT_GAP,
				TRANSIENT_GAP, TRANSIENT_GAP, TRANSIENT_GAP));
		
		// label: grid name
		JLabel gridLabel = new JLabel(GRID_LABEL_PREFIX + data.gridName);
		gridLabel.setBorder(BorderFactory.createEmptyBorder(0, TRANSIENT_GAP, 0, TRANSIENT_GAP));
		
		// checkbox
		checkBox = new JCheckBox();
		checkBox.setBackground(BG_DEFAULT);
		checkBox.setEnabled(false);
		
		//collection_size
		JLabel collSizeLabel = new JLabel(COLL_SIZE_PREFIX + data.collectionSize);
		collSizeLabel.setBorder(BorderFactory.createEmptyBorder(0, TRANSIENT_GAP, 0, TRANSIENT_GAP));
		
		// arrange: left side
		if (align.isLeft()) {
			
			// label
			c.fill = GridBagConstraints.HORIZONTAL;
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 0;
			c.gridy = 0;
			add(label, c);
			
			// checkbox
			c.anchor = GridBagConstraints.LINE_END;
			c.weightx = 0;
			c.gridx = 1;
			c.gridy = 0;
			add(checkBox, c);
			
			// grid
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 0;
			c.gridy = 1;
			add(gridLabel, c);
			
			//collection_size
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 0;
			c.gridy = 2;
			add(collSizeLabel, c);
		} 
		
		// arrange: right side
		else {
			
			// checkbox
			c.fill = GridBagConstraints.HORIZONTAL;
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 0;
			c.gridx = 0;
			c.gridy = 0;
			add(checkBox, c);
			
			// label
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 1;
			c.gridy = 0;
			add(label, c);
			
			// grid
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 1;
			c.gridy = 1;
			add(gridLabel, c);
			
			//collection_size
			c.anchor = GridBagConstraints.LINE_START;
			c.weightx = 1;
			c.gridx = 1;
			c.gridy = 2;
			add(collSizeLabel, c);
		}

		checkBox.addActionListener(this);
		addMouseListener(this);
	}
	
	public Align getAlign() {
		return align;
	}
	
	public int getIndex() {
		return index;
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
	
	@Override
	public void actionPerformed(ActionEvent actionEvent) {

		// if the other side is not loaded do nothing
		if (!guiController.isStateFullyLoaded()) {
			return;
		}
		
		if (checkBox.isSelected()) { // checkbox has been checked
			guiController.onTransientCheckBoxCheck(align, index);
		} else {	// checkbox has been unchecked
			guiController.onTransientCheckBoxUncheck(align, index);
		}
	}

	public void setPairedWith(TransientPanel panel) {
		pairedPanel = panel;
		if (panel == null && isSelectedState) {
			setSelectedState(false);
		}
	}
	
	public TransientPanel getPairedPanel() {
		return pairedPanel;
	}
	
	public void setSelectedState(boolean selected) {
		isSelectedState = selected;
		highlightedBgColor = selected ? BG_SELECTED_UNDER_MOUSE : BG_UNDER_MOUSE;
		setBackground(bgColor = selected ? BG_SELECTED_STATE : BG_DEFAULT);
	}

	@Override
	public void mouseClicked(final MouseEvent e) {
		
		//workaround to skip single click, if the user makes double click
		if (e.getClickCount() == 2) {
			wasDoubleClick  = true;
			guiController.onTransientPanelDoubleClick(this);
		} else {
			Integer timerinterval = (Integer) Toolkit.getDefaultToolkit().getDesktopProperty("awt.multiClickInterval");
			if (timerinterval == null) {
				timerinterval = Integer.valueOf(400); //in millisec
			}
            Timer timer = new Timer(timerinterval.intValue(), new ActionListener() {

                public void actionPerformed(ActionEvent evt) {
                    if (wasDoubleClick) {
                        wasDoubleClick = false; // reset flag
                    } else {
                    	guiController.onTransientPanelSingleClick(TransientPanel.this, e.isControlDown() || e.isMetaDown());
                    }
                }
            });
            timer.setRepeats(false);
            timer.start();
		}
	}
	
	public void highlightBackground(boolean highlight) {
		
		if (isBgHighlighted == highlight) {
			return;
		}
		
		isBgHighlighted = highlight;
		
		Color color = isBgHighlighted ? highlightedBgColor : bgColor;
		
		setBackground(color);
		if (pairedPanel != null) {
			pairedPanel.setBackground(color);
		}
	}

	@Override
	public void mouseEntered(MouseEvent e) {
		
		//workaround to keep only one transient panel highlighted.
		// details: http://stackoverflow.com/questions/1769122/swing-wont-trigger-mouseentered-mouseexited-properly-after-mouse-wheel-events
		if (listener != null) {
			listener.onMouseCursorViewExit(this);
		}
		
		highlightBackground(true);
	}

	@Override
	public void mouseExited(MouseEvent e) {
		highlightBackground(false);
	}

	@Override
	public void mousePressed(MouseEvent e) {}
	
	@Override
	public void mouseReleased(MouseEvent e) {}

}
