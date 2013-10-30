package gui.dialog.tabpanel;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import gui.dialog.CouplingDialog;
import gui.dialog.collector.Collector;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.SwingUtilities;
import javax.swing.border.EmptyBorder;

public abstract class TabPanel extends JPanel implements TabPanelInterface {

	private static final long serialVersionUID = 2049961763853894034L;
	
	protected CouplingDialog parent;
	protected Collector collector;
	
	protected String transientStandardName;
	protected String grid1;
	protected String grid2;
	protected String grids;

	public TabPanel(CouplingDialog parent, Collector collector,
			String transientStandardName, String grid1, String grid2) {
		this.parent = parent;
		this.collector = collector;
		this.transientStandardName = transientStandardName;
		this.grid1 = grid1;
		this.grid2 = grid2;
		this.grids = grid1 + " --> " + grid2;
	}
	
	@Override
	public final void onCollect() {
		collect();
	}
	
	protected abstract void collect();
	
	protected abstract void createLayout();
	
	protected JPanel createBottomPanel() {
		JPanel bottom = new JPanel();
		final JButton button = new JButton("Save");
		button.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				saveButtonActionPerformed();
			}
		});
		bottom.add(button);
		return bottom;
	}
	
	protected void saveButtonActionPerformed() {
		collector.collectAll();
	}
	
	protected JPanel createHeadlinePanel(String title) {
		JPanel headlinePanel = new JPanel();
		headlinePanel.setLayout(new BoxLayout(headlinePanel,
				BoxLayout.PAGE_AXIS));
		headlinePanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		JLabel label = new JLabel(title + " for transient \n'"
				+ transientStandardName + "'");
		JLabel gridsLabel = new JLabel("with grids " + grids);
		headlinePanel.add(label);
		headlinePanel.add(gridsLabel);
		return headlinePanel;
	}	
	
	protected static JPanel createCenterPanel() {
		JPanel centerPanel = new JPanel();
		centerPanel.setLayout(new BoxLayout(centerPanel, BoxLayout.PAGE_AXIS));
		centerPanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		return centerPanel;
	}
	
	protected void pack() {
		parent.pack();
	}
}
