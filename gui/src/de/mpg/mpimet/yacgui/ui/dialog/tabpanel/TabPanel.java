package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.EmptyBorder;

import de.mpg.mpimet.yacgui.model.Connection;
import de.mpg.mpimet.yacgui.model.Model.CouplingData;
import de.mpg.mpimet.yacgui.ui.dialog.CouplingDialog;
import de.mpg.mpimet.yacgui.ui.dialog.collector.Collector;

public abstract class TabPanel extends JPanel implements TabPanelInterface {

	private static final long serialVersionUID = 2049961763853894034L;

	private static final String LABEL_SAVE = "Save";
	private static final String LABEL_CLOSE = "Close";
	
	protected Collector collector;
	
	protected Connection connection;
	protected String dialogDescription;
	protected CouplingData couplingData;
	
	public interface WindowSizeListener {
		public void updateWindowSize();
	}
	
	protected WindowSizeListener windowSizeListener;

	public TabPanel(Collector collector, Connection connection, WindowSizeListener listener, 
			String dialogDescription, CouplingData couplingData) {
		this.collector = collector;
		this.connection = connection;
		this.windowSizeListener = listener;
		this.dialogDescription = dialogDescription;
		this.couplingData = couplingData;
	}
	
	@Override
	public final void onCollect() {
		collect();
	}
	
	protected abstract void collect();
	
	protected abstract void createLayout();
	
	protected JPanel createBottomPanel() {
		JPanel bottom = new JPanel();
		final JButton saveButton = new JButton(LABEL_SAVE);
		saveButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				saveButtonActionPerformed();
			}
		});
		bottom.add(saveButton);
		final JButton closeButton = new JButton(LABEL_CLOSE);
		closeButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				((CouplingDialog) TabPanel.this.windowSizeListener).dispose();
			}
		});
		bottom.add(closeButton);
		return bottom;
	}
	
	protected void saveButtonActionPerformed() {
		collector.collectAll();
	}
	
	protected JPanel createHeadlinePanel() {
		JPanel headlinePanel = new JPanel();
		headlinePanel.setLayout(new BoxLayout(headlinePanel, BoxLayout.PAGE_AXIS));
		headlinePanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		JLabel label = new JLabel(convertToMultiline(dialogDescription));
		headlinePanel.add(label);
		return headlinePanel;
	}	
	
	protected static JPanel createCenterPanel() {
		JPanel centerPanel = new JPanel();
		centerPanel.setLayout(new BoxLayout(centerPanel, BoxLayout.PAGE_AXIS));
		centerPanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		return centerPanel;
	}
	
	protected void pack() {
		windowSizeListener.updateWindowSize();
	}
	
	public static String convertToMultiline(String orig) {
	    return "<html>" + orig.replaceAll("\n", "<br>") + "</html>";
	}
}
