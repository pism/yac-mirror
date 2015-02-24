package de.mpg.mpimet.yacgui.ui.couple;

import java.awt.Dimension;
import java.util.ArrayList;
import java.util.List;

import javax.swing.BorderFactory;
import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.JPanel;

public class CoupleSelectionPanel extends JPanel {

	private static final long serialVersionUID = -3753866246515500971L;
	
	private static final int MARGIN = 10;
	
	private List<CouplePanel> couplePanels;

	public CoupleSelectionPanel() {
		createLayout();
	}
	
	private void createLayout() {
		
		// init layout
		final CoupleSelectionPanel target = CoupleSelectionPanel.this;
		setLayout(new BoxLayout(target, BoxLayout.PAGE_AXIS));
		setBorder(BorderFactory.createEmptyBorder(MARGIN, MARGIN, MARGIN, 
				MARGIN));
		couplePanels = new ArrayList<CouplePanel>();
		
		// add couple panels
		addCouplePanel();
		addCouplePanel();
		add(Box.createVerticalGlue());
	}
	
	public void addCouplePanel() {
		int index = couplePanels.size() + 1;
		CouplePanel couplePanel = new CouplePanel(index);
		couplePanels.add(couplePanel);
		add(couplePanel);
		add(Box.createRigidArea(new Dimension(0, MARGIN)));
	}
}
