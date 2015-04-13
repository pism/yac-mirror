package de.mpg.mpimet.yacgui.ui.dialog;

import javax.swing.JDialog;
import javax.swing.JTabbedPane;

import de.mpg.mpimet.yacgui.model.Connection;
import de.mpg.mpimet.yacgui.model.Model.CouplingData;
import de.mpg.mpimet.yacgui.ui.dialog.collector.Collector;
import de.mpg.mpimet.yacgui.ui.dialog.collector.TabPanelCollectEventListener;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.InterpolationTabPanel;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.MoreTabPanel;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.TimestepTabPanel;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.TabPanel.WindowSizeListener;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;

public class CouplingDialog extends JDialog implements WindowSizeListener {

	private static final long serialVersionUID = 5283512859321606370L;
	
	private static final String INTERPOLATION = "Interpolation";
	private static final String TIMESTEP = "Timestep";
	private static final String MORE = "More";
	
	protected Connection connection;

	public CouplingDialog(String dialogCaption, String dialogDescription, Connection connection,
			TimestepUnit timestepUnit, CouplingData couplingData) {
		super((JDialog) null, true);
		
		this.connection = connection;
		
		setTitle(dialogCaption);
		
		Collector collector = new Collector();
		
		InterpolationTabPanel interpolationTab = new InterpolationTabPanel(collector, connection,
				this, dialogDescription, couplingData);
		
		TimestepTabPanel timestepTab = new TimestepTabPanel(collector, connection, this, 
				dialogDescription, timestepUnit, couplingData);
		
		MoreTabPanel moreTab = new MoreTabPanel(collector, connection, this, dialogDescription, couplingData);
		
		collector.addCollectEventListener(new TabPanelCollectEventListener(interpolationTab));
		collector.addCollectEventListener(new TabPanelCollectEventListener(timestepTab));
		collector.addCollectEventListener(new TabPanelCollectEventListener(moreTab));
		
		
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
