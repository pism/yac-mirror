package gui.dialog;

import gui.dialog.collector.Collector;
import gui.dialog.collector.TabPanelCollectEventListener;
import gui.dialog.tabpanel.InterpolationTabPanel;
import gui.dialog.tabpanel.MoreTabPanel;
import gui.dialog.tabpanel.TabPanel.WindowSizeListener;
import gui.dialog.tabpanel.TimestepTabPanel;

import javax.swing.JDialog;
import javax.swing.JTabbedPane;

import model.Connection;

public class CouplingDialog extends JDialog implements WindowSizeListener {

	private static final long serialVersionUID = 5283512859321606370L;
	
	private static final String INTERPOLATION = "Interpolation";
	private static final String TIMESTEP = "Timestep";
	private static final String MORE = "More";
	
	protected Connection connection;

	public CouplingDialog(Connection connection, String transientStandardName,
			String grid1, String grid2) {
		super();
		
		this.connection = connection;
		
		setTitle("Coupling " + transientStandardName);
		
		Collector collector = new Collector();
		
		InterpolationTabPanel interpolationTab = new InterpolationTabPanel(
				collector, connection, this, transientStandardName, grid1,
				grid2);
		TimestepTabPanel timestepTab = new TimestepTabPanel(collector,
				connection, this, transientStandardName, grid1, grid2);
		MoreTabPanel moreTab = new MoreTabPanel(collector, connection, this,
				transientStandardName, grid1, grid2);
		
		TabPanelCollectEventListener interpolationTabListener = 
				new TabPanelCollectEventListener(interpolationTab);
		TabPanelCollectEventListener timestepTabListener = 
				new TabPanelCollectEventListener(timestepTab);
		TabPanelCollectEventListener moreTabListener =
				new TabPanelCollectEventListener(moreTab);
		collector.addCollectEventListener(interpolationTabListener);
		collector.addCollectEventListener(timestepTabListener);
		collector.addCollectEventListener(moreTabListener);
		
		JTabbedPane tabbedPane = new JTabbedPane();
		tabbedPane.addTab(INTERPOLATION, interpolationTab);
		tabbedPane.addTab(TIMESTEP, timestepTab);
		tabbedPane.addTab(MORE, moreTab);
		setContentPane(tabbedPane);
		pack();
	}

	@Override
	public void updateWindowSize() {
		pack();
	}

}
